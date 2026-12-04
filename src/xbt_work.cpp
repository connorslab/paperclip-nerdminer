/*
   BLAKE2 reference source code package - reference C implementations

   Copyright 2012, Samuel Neves <sneves@dei.uc.pt>.  You may use this under the
   terms of the CC0, the OpenSSL Licence, or the Apache Public License 2.0, at
   your option.  The terms of these licenses can be found at:

   - CC0 1.0 Universal : http://creativecommons.org/publicdomain/zero/1.0
   - OpenSSL license   : https://www.openssl.org/source/license.html
   - Apache 2.0        : http://www.apache.org/licenses/LICENSE-2.0

   More information about the BLAKE2 hash function can be found at
   https://blake2.net.
*/

#include "xbt_work.h"
#include <cmath>
#include <cstring>
#include <limits>

namespace xbt {
namespace {
// Samuel Neves' BLAKE2 reference compression, adapted for the two single-block
// XBT inputs. CC0 1.0. Upstream: https://github.com/BLAKE2/BLAKE2/tree/master/ref
static const uint64_t blake2b_IV[8] = {
	0x6a09e667f3bcc908ULL, 0xbb67ae8584caa73bULL,
	0x3c6ef372fe94f82bULL, 0xa54ff53a5f1d36f1ULL,
	0x510e527fade682d1ULL, 0x9b05688c2b3e6c1fULL,
	0x1f83d9abfb41bd6bULL, 0x5be0cd19137e2179ULL
};

static const uint8_t blake2b_sigma[12][16] = {
	{  0,  1,  2,  3,  4,  5,  6,  7,  8,  9, 10, 11, 12, 13, 14, 15 },
	{ 14, 10,  4,  8,  9, 15, 13,  6,  1, 12,  0,  2, 11,  7,  5,  3 },
	{ 11,  8, 12,  0,  5,  2, 15, 13, 10, 14,  3,  6,  7,  1,  9,  4 },
	{  7,  9,  3,  1, 13, 12, 11, 14,  2,  6,  5, 10,  4,  0, 15,  8 },
	{  9,  0,  5,  7,  2,  4, 10, 15, 14,  1, 11, 12,  6,  8,  3, 13 },
	{  2, 12,  6, 10,  0, 11,  8,  3,  4, 13,  7,  5, 15, 14,  1,  9 },
	{ 12,  5,  1, 15, 14, 13,  4, 10,  0,  7,  6,  3,  9,  2,  8, 11 },
	{ 13, 11,  7, 14, 12,  1,  3,  9,  5,  0, 15,  4,  8,  6,  2, 10 },
	{  6, 15, 14,  9, 11,  3,  0,  8, 12,  2, 13,  7,  1,  4, 10,  5 },
	{ 10,  2,  8,  4,  7,  6,  1,  5, 15, 11,  9, 14,  3, 12, 13,  0 },
	{  0,  1,  2,  3,  4,  5,  6,  7,  8,  9, 10, 11, 12, 13, 14, 15 },
	{ 14, 10,  4,  8,  9, 15, 13,  6,  1, 12,  0,  2, 11,  7,  5,  3 }
};

static uint64_t load_le64(const uint8_t *p)
{
	return (uint64_t)p[0] | ((uint64_t)p[1] << 8) | ((uint64_t)p[2] << 16)
		| ((uint64_t)p[3] << 24) | ((uint64_t)p[4] << 32)
		| ((uint64_t)p[5] << 40) | ((uint64_t)p[6] << 48)
		| ((uint64_t)p[7] << 56);
}

static void store_le64(uint8_t *p, uint64_t v)
{
	for (size_t i = 0; i < 8; i++)
		p[i] = (uint8_t)(v >> (8 * i));
}

static uint64_t rotr64(uint64_t v, unsigned int n)
{
	return (v >> n) | (v << (64 - n));
}

#define G(r, i, a, b, c, d)					\
	do {							\
		a = a + b + m[blake2b_sigma[r][2 * i + 0]];	\
		d = rotr64(d ^ a, 32);				\
		c = c + d;					\
		b = rotr64(b ^ c, 24);				\
		a = a + b + m[blake2b_sigma[r][2 * i + 1]];	\
		d = rotr64(d ^ a, 16);				\
		c = c + d;					\
		b = rotr64(b ^ c, 63);				\
	} while (0)

#define ROUND(r)					\
	do {						\
		G(r, 0, v[ 0], v[ 4], v[ 8], v[12]);	\
		G(r, 1, v[ 1], v[ 5], v[ 9], v[13]);	\
		G(r, 2, v[ 2], v[ 6], v[10], v[14]);	\
		G(r, 3, v[ 3], v[ 7], v[11], v[15]);	\
		G(r, 4, v[ 0], v[ 5], v[10], v[15]);	\
		G(r, 5, v[ 1], v[ 6], v[11], v[12]);	\
		G(r, 6, v[ 2], v[ 7], v[ 8], v[13]);	\
		G(r, 7, v[ 3], v[ 4], v[ 9], v[14]);	\
	} while (0)


// Both the 52-byte leaf and the 80-byte ASIC input fit in the final block.
template<size_t N>
Hash blake2b256(const std::array<uint8_t, N> &input)
{
    static_assert(N <= 128, "single-block BLAKE2b input");
    uint8_t block[128]{};
    memcpy(block, input.data(), N);
    uint64_t m[16], v[16];
    for (unsigned i = 0; i < 16; ++i) m[i] = load_le64(block + 8 * i);
    memcpy(v, blake2b_IV, 64);
    memcpy(v + 8, blake2b_IV, 64);
    v[0] ^= 0x01010020; // sequential, unkeyed, 32-byte digest
    v[12] ^= N;
    v[14] = ~v[14]; // final block
    for (unsigned r = 0; r < 12; ++r) ROUND(r);
    Hash digest;
    for (unsigned i = 0; i < 4; ++i) {
        const uint64_t initial = blake2b_IV[i] ^ (i == 0 ? 0x01010020 : 0);
        store_le64(digest.data() + 8 * i, initial ^ v[i] ^ v[i + 8]);
    }
    return digest;
}
#undef G
#undef ROUND

int nibble(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}
} // namespace

bool decodeHex(const char *str, uint8_t *out, size_t size)
{
    if (!str || strlen(str) != size * 2) return false;
    for (size_t i = 0; i < size; ++i) {
        int hi = nibble(str[2 * i]), lo = nibble(str[2 * i + 1]);
        if (hi < 0 || lo < 0) return false;
        out[i] = static_cast<uint8_t>((hi << 4) | lo);
    }
    return true;
}

void encodeHex(const uint8_t *bytes, size_t size, char *out)
{
    static const char digits[] = "0123456789abcdef";
    for (size_t i = 0; i < size; ++i) {
        *out++ = digits[bytes[i] >> 4];
        *out++ = digits[bytes[i] & 15];
    }
    *out = 0;
}

Field littleEndian(uint64_t value)
{
    Field field;
    store_le64(field.data(), value);
    return field;
}

Hash shareTarget(uint64_t difficulty)
{
    // RATUM serves floor(log2(difficulty)) as the PoT. pdiff one is 2^224.
    unsigned bit = 224;
    while (difficulty > 1) {
        difficulty >>= 1;
        --bit;
    }
    Hash target{};
    target[31 - bit / 8] = 1u << (bit % 8);
    return target;
}

bool meetsTarget(const Hash &digest, const Hash &target)
{
    return memcmp(digest.data(), target.data(), digest.size()) <= 0;
}

double hashDifficulty(const Hash &digest)
{
    double value = 0;
    for (uint8_t byte : digest) value = value * 256.0 + byte;
    return value ? std::ldexp(1.0, 224) / value : std::numeric_limits<double>::max();
}

Header makeHeader(const Job &job, const Field &extra1, const Field &extra2)
{
    std::array<uint8_t, 52> leaf{}; // Sia leaf tag 00, then coinb1 = 000000 || H2
    memcpy(leaf.data() + 4, job.h2.data(), 32);
    memcpy(leaf.data() + 36, extra1.data(), 8);
    memcpy(leaf.data() + 44, extra2.data(), 8);
    Hash root = blake2b256(leaf);
    Header header{};
    memcpy(header.data(), job.parent.data(), 32);
    memcpy(header.data() + 40, job.time.data(), 8);
    memcpy(header.data() + 48, root.data(), 32);
    return header;
}

Hash hashHeader(const Header &header)
{
    return blake2b256(header);
}

void Search::start(const Job &job, const Field &extra1, uint64_t extra2, uint64_t nonce)
{
    job_ = job;
    extra1_ = extra1;
    extra2_ = extra2;
    nonce_ = nonce;
    header_ = makeHeader(job_, extra1_, littleEndian(extra2_));
}

unsigned Search::scan(unsigned limit, Hash &best, Share &share, bool &found)
{
    found = false;
    for (unsigned i = 0; i < limit; ++i) {
        store_le64(header_.data() + 32, nonce_);
        Hash digest = hashHeader(header_);
        if (digest < best) best = digest;
        found = meetsTarget(digest, job_.target);
        if (found) {
            memcpy(share.jobId, job_.id, sizeof(share.jobId));
            share.time = job_.time;
            share.nonce = littleEndian(nonce_);
            share.extra2 = littleEndian(extra2_);
        }
        if (++nonce_ == 0) header_ = makeHeader(job_, extra1_, littleEndian(++extra2_));
        if (found) return i + 1;
    }
    return limit;
}
} // namespace xbt
