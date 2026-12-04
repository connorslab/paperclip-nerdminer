#pragma once
#include <array>
#include <stddef.h>
#include <stdint.h>

namespace xbt {
using Hash = std::array<uint8_t, 32>;
using Field = std::array<uint8_t, 8>;
using Header = std::array<uint8_t, 80>;

struct Job {
    char id[32]{};
    Hash parent{};
    Hash h2{};
    Field time{};
    Hash target{};
};

struct Share {
    char jobId[32]{};
    Field extra2{}, time{}, nonce{};
};

bool decodeHex(const char *str, uint8_t *out, size_t size);
void encodeHex(const uint8_t *bytes, size_t size, char *out);
Field littleEndian(uint64_t value);
Hash shareTarget(uint64_t difficulty);
bool meetsTarget(const Hash &digest, const Hash &target);
double hashDifficulty(const Hash &digest);
Hash hashHeader(const Header &header);
Header makeHeader(const Job &job, const Field &extra1, const Field &extra2);

// One search cursor per connection. A new leaf gives even a repeated notify fresh work.
class Search {
public:
    explicit Search(uint64_t firstExtra2 = 0) : extra2_(firstExtra2 - 1) {}
    void start(const Job &job, const Field &extra1, uint64_t extra2, uint64_t nonce = 0);
    uint64_t nextExtra2() const { return extra2_ + 1; }
    // Stops at the first hit or the batch limit. Returns actual hashes performed.
    unsigned scan(unsigned limit, Hash &best, Share &share, bool &found);
private:
    Job job_{};
    Field extra1_{};
    uint64_t extra2_;
    uint64_t nonce_ = 0;
    Header header_{};
};
} // namespace xbt
