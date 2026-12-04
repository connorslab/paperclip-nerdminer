// Host: c++ -std=c++11 -I/path/to/ArduinoJson/src test/xbt_snapshot_test.cpp -o test-xbt
// Live: curl -fsS https://xbt.live/api/snapshot | ./test-xbt --live
#include "../src/xbt_snapshot.h"
#include <cassert>
#include <chrono>
#include <cstring>
#include <iostream>
#include <sstream>

static xbt::Snapshot decode(const char* json) {
    std::istringstream input(json);
    return xbt::readSnapshot(input);
}

int main(int argc, char** argv) {
    if (argc == 2 && std::strcmp(argv[1], "--live") == 0) {
        const auto live = xbt::readSnapshot(std::cin);
        const auto now = std::chrono::system_clock::now().time_since_epoch();
        assert(live.fresh(std::chrono::duration_cast<std::chrono::milliseconds>(now).count()));
        assert(std::isfinite(live.price) && live.height && std::isfinite(live.hashrate));
        assert(std::isfinite(live.difficulty) && live.blocksLeft >= 0 && std::isfinite(live.halfHourFee));
        char price[24];
        std::cout << xbt::priceText(live.price, price) << " XBT/USD, height " << live.height
                  << ", updated " << live.updated << '\n';
        return 0;
    }
    // The snapshot contains both headline XBT/USD and an unrelated BTC/USD quote.
    const auto s = decode(R"({
        "updated":1796426546220,"btcUsd":44686.85,"price":124.59,
        "venues":[{"price":199}],"height":984823,"difficulty":27918475350206210000,
        "hashrate":44631163591018300,"retarget":{"remainingBlocks":1001},
        "halving":{"height":1050000,"blocksLeft":65177},
        "fees":{"fastestFee":2,"halfHourFee":1.5,"hourFee":1,"economyFee":0.5,"minimumFee":0}
    })");
    char buf[24];
    assert(std::strcmp(xbt::priceText(s.price, buf), "$124.59") == 0);
    assert(s.height == 984823 && s.blocksLeft == 65177);
    assert(s.hashrate == 44631163591018300.0 && s.difficulty == 27918475350206210000.0);
    assert(s.fastestFee == 2 && s.halfHourFee == 1.5 && s.hourFee == 1);
    assert(s.economyFee == 0.5 && s.minimumFee == 0);
    assert(s.updated == 1796426546220LL && s.fresh(s.updated + xbt::maxAgeMs));
    assert(!s.fresh(s.updated + xbt::maxAgeMs + 1));
    assert(!s.fresh(s.updated - 5001) && !s.fresh(0));

    for (auto bad : {"{}", "[]", "{", R"({"updated":"1796426546220","price":1})",
                     R"({"updated":1796426546220,"price":1,)"}) {
        assert(!decode(bad).fresh(s.updated));
    }
    for (auto field : {"null", "false", "\"12.5\"", "-1", "0", "1e1000"}) {
        const std::string json = std::string("{\"updated\":1796426546220,\"price\":") + field + "}";
        assert(std::strcmp(xbt::priceText(decode(json.c_str()).price, buf), "--") == 0);
    }
    const auto partial = decode(R"({"updated":1796426546220,"btcUsd":44000,"height":984823,
        "halving":{"height":1050000,"blocksLeft":1001},"fees":{"minimumFee":-1}})");
    assert(partial.fresh(s.updated) && partial.height == s.height);
    assert(std::isnan(partial.price) && std::isnan(partial.minimumFee));
    assert(std::isnan(partial.halfHourFee) && std::isnan(partial.hashrate) && partial.blocksLeft == -1);
    assert(decode(R"({"updated":1,"height":-1})").height == 0);
    assert(std::strcmp(xbt::priceText(0.001, buf), "<$0.01") == 0);
    assert(std::strcmp(xbt::priceText(0.01, buf), "$0.01") == 0);
    assert(std::strcmp(xbt::priceText(1e200, buf), "--") == 0);
}
