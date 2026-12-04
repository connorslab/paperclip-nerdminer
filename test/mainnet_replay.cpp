// Profile-0 Knots block 977759 from Paperclip TEOS's xbt-headers.json.
// The parent commitment and H2 are calculated from that 164-byte header.
// The zero XOR key makes the ASIC digest equal to the explorer block hash.
#include "xbt_work.h"
#include <cassert>
#include <cstring>

int main() {
    xbt::Job job{};
    std::strcpy(job.id, "replay-977759");
    xbt::Field extra1;
    xbt::Hash expected;
    assert(xbt::decodeHex("000000000000920f649f5bbc42d2792a4d9516341cad462bcc978405e94cf0bc", job.parent.data(), 32));
    assert(xbt::decodeHex("150b5a585b503fc86086e259ea4459198c22ddd6323eb0a414afc7b39b72bee2", job.h2.data(), 32));
    assert(xbt::decodeHex("0000000050cdd36a", job.time.data(), 8));
    assert(xbt::decodeHex("00000000b00cf00d", extra1.data(), 8));
    assert(xbt::decodeHex("0000000000000000d51379075f1d80418f2010678e0fbaa46681738a386e40c1", expected.data(), 32));
    job.target = xbt::shareTarget(16384);
    constexpr uint64_t nonce = 0xfab04e28ceb09db1ULL;
    xbt::Search search;
    search.start(job, extra1, 42, nonce - 2);
    xbt::Share share;
    xbt::Hash best;
    best.fill(0xff);
    bool found = false;
    assert(search.scan(3, best, share, found) == 3 && found);
    assert(best == expected && !std::strcmp(share.jobId, job.id));
    assert(share.nonce == xbt::littleEndian(nonce));
    assert(share.extra2 == xbt::littleEndian(42) && share.time == job.time);
}
