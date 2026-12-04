#pragma once

#include <ArduinoJson.h>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <initializer_list>

namespace xbt {

constexpr uint32_t halvingInterval = 210000;
constexpr uint32_t refreshMs = 60000;
constexpr int64_t maxAgeMs = 120000;

struct Snapshot {
    int64_t updated = 0;  // UTC Unix milliseconds from xbt.live
    double price = NAN;
    double hashrate = NAN;  // H/s
    double difficulty = NAN;
    uint32_t height = 0;
    int32_t blocksLeft = -1;
    double halfHourFee = NAN;
    double fastestFee = NAN;
    double hourFee = NAN;
    double economyFee = NAN;
    double minimumFee = NAN;

    bool fresh(int64_t now) const {
        return updated > 0 && updated <= now + 5000 && updated >= now - maxAgeMs;
    }
};

inline double number(JsonVariantConst value, bool allowZero = false) {
    if (!value.is<double>()) return NAN;
    const double n = value.as<double>();
    return std::isfinite(n) && (n > 0 || (allowZero && n == 0)) ? n : NAN;
}

// Parse only the display fields. History, blocks and pool arrays stay out of RAM.
template <typename Input>
Snapshot readSnapshot(Input& input) {
    constexpr size_t slots = JSON_OBJECT_SIZE(7) + JSON_OBJECT_SIZE(2) + JSON_OBJECT_SIZE(5);
    StaticJsonDocument<slots> filter;
    for (const char* key : {"updated", "price", "height", "hashrate", "difficulty"})
        filter[key] = true;
    filter["halving"]["height"] = true;
    filter["halving"]["blocksLeft"] = true;
    for (const char* key : {"fastestFee", "halfHourFee", "hourFee", "economyFee", "minimumFee"})
        filter["fees"][key] = true;

    Snapshot s;
    StaticJsonDocument<slots + 256> doc;  // space for keys copied from the stream
    if (deserializeJson(doc, input, DeserializationOption::Filter(filter))) return s;
    if (!doc["updated"].is<int64_t>()) return s;
    s.updated = doc["updated"].as<int64_t>();
    s.price = number(doc["price"]);
    s.hashrate = number(doc["hashrate"]);
    s.difficulty = number(doc["difficulty"]);
    if (doc["height"].is<uint32_t>()) s.height = doc["height"].as<uint32_t>();

    const JsonObjectConst halving = doc["halving"];
    if (s.height && halving["height"].is<uint32_t>() && halving["blocksLeft"].is<uint32_t>()) {
        const uint32_t next = halving["height"];
        const uint32_t left = halving["blocksLeft"];
        if (next > s.height && next % halvingInterval == 0 &&
            left == next - s.height && left <= halvingInterval)
            s.blocksLeft = left;
    }
    const JsonObjectConst fees = doc["fees"];
    s.halfHourFee = number(fees["halfHourFee"], true);
    s.fastestFee = number(fees["fastestFee"], true);
    s.hourFee = number(fees["hourFee"], true);
    s.economyFee = number(fees["economyFee"], true);
    s.minimumFee = number(fees["minimumFee"], true);
    return s;
}

template <size_t N>
const char* priceText(double price, char (&buffer)[N]) {
    if (!std::isfinite(price) || price <= 0) return "--";
    if (price < 0.01) return "<$0.01";
    const int len = std::snprintf(buffer, N, "$%.2f", price);
    return len > 0 && static_cast<size_t>(len) < N ? buffer : "--";
}

} // namespace xbt
