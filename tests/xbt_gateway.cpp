#include "stratum.h"
#include <ArduinoJson.h>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>

using namespace xbt;

// Public port 3333 subscribe/difficulty/notify capture, 2026-12-04.
// Only the worker subscription was sent. No shares from that session were submitted.
const char *sub = R"({"error":null,"id":1,"result":[[["mining.notify","b10b4c391"],["mining.set_difficulty","b10b4c392"]],"00000000b10b4c39",8]})";
const char *diff = R"({"id":null,"method":"mining.set_difficulty","params":[16384]})";
const char *notify = R"({"id":null,"method":"mining.notify","params":["6b134b7456c08801","000000000000fa15216d7d2956ee3b5a46f84a646808751b5e96c734ce2288aa","000000deacd185a87a5419a96c81ac316692d59725f5c19f0dbcbd65c55b47249a00f4","",[],"","1b03ffff","744b136b00000000",true]})";
const char *auth = R"({"error":null,"id":2,"result":true})";

template<size_t N>
std::array<uint8_t, N> bytes(const char *hex)
{
    std::array<uint8_t, N> out;
    assert(decodeHex(hex, out.data(), N));
    return out;
}

Event feed(Lines &lines, Session &session, const std::string &line)
{
    for (char c : line) assert(lines.push(c, session) == Event::None);
    return lines.push('\n', session);
}

std::string replace(std::string s, const char *from, const char *to)
{
    s.replace(s.find(from), strlen(from), to);
    return s;
}

void production()
{
    Session s;
    Lines lines;
    char frame[512];
    const char *user = "address.worker";
    assert(s.subscribe(frame, sizeof(frame)));
    StaticJsonDocument<512> doc;
    assert(!deserializeJson(doc, static_cast<const char *>(frame)));
    assert(doc["id"] == 1 && doc["method"] == "mining.subscribe");
    assert(s.authorize(user, "ab\"c\\d", frame, sizeof(frame)));
    assert(!deserializeJson(doc, static_cast<const char *>(frame)));
    assert(doc["id"] == 2 && doc["params"][1] == "ab\"c\\d");
    assert(feed(lines, s, std::string(sub) + "\r") == Event::None);
    assert(feed(lines, s, diff) == Event::None);
    assert(feed(lines, s, notify) == Event::JobReceived && !s.ready());
    assert(feed(lines, s, auth) == Event::None && s.ready());

    // Independent Python hashlib.blake2b(..., digest_size=32) of this capture,
    // extranonce2 and nonce both zero. Exercise the production notify parser.
    Hash best;
    best.fill(0xff);
    Share share;
    bool found;
    assert(s.search.scan(1, best, share, found) == 1 && !found);
    assert(best == bytes<32>("6762ca91b9fa7f908dfe7f3b61a01faccfec91e11842bee51f12482ab034dc16"));
    // A non-clean retransmission of the same job must not replay nonce zero on the same leaf.
    assert(feed(lines, s, replace(notify, "true", "false")) == Event::JobReceived);
    best.fill(0xff);
    assert(s.search.scan(1, best, share, found) == 1 && !found);
    assert(best == bytes<32>("13b7c32ffd69294004d6047f9f43405b12595851e81cb4dc1cec40eaf008cb1b"));
    assert(shareTarget(16384) == bytes<32>("0000000000040000000000000000000000000000000000000000000000000000"));
}

// Profile-0 fields recovered from mainnet block 984823 via Paperclip Electrum 1.8.
// H2 and hidden parent were derived from the 164-byte header following RATUM core
// HeaderV2::precompute; block 984824's prev_block supplies the expected digest.
// The opaque job id and reply ids here belong only to this offline replay.
void winningSubmit(bool accept)
{
    Session s(2, UINT64_C(0x793560e9575580fd)); // one nonce before the mined proof
    Lines lines;
    const char *job = R"({"method":"mining.notify","params":["Q6b134b7456c08801","000000000000869ebacd6e74a1c5eac89bd70ff789c3c5872b197e259bbf4f23","00000070abc094e49fa4ab57dce3ef68f1b7ce6cadc32063d91437e0e2fc554cd15fdb","",[],"","1b03ffff","000000000b4b136b",true]})";
    assert(feed(lines, s, diff) == Event::None);
    assert(feed(lines, s, job) == Event::JobReceived);
    assert(feed(lines, s, auth) == Event::None && !s.ready());
    assert(feed(lines, s, replace(sub, "00000000b10b4c39", "00000000b10cf00d")) == Event::None);
    assert(s.ready());
    // A new difficulty without a notify leaves the current job at its assigned target.
    assert(feed(lines, s, replace(diff, "16384", "9223372036854775808")) == Event::None);
    Hash best;
    best.fill(0xff);
    Share share;
    bool found;
    assert(s.search.scan(5, best, share, found) == 2 && found);
    assert(best == bytes<32>("0000000000000000079eff49e3ecb3cb2e656fccab541bc3fb339959ca20aa1d"));
    char out[512];
    const char *user = "bc1qw508d6qejxtdg4y5r3zarvary0c5xw7kv8f3t4.esp";
    assert(!s.submit(user, share, out, 8) && !s.awaitingShare());
    size_t n = s.submit(user, share, out, sizeof(out));
    assert(n && n == strlen(out) && out[n - 1] == '\n');
    StaticJsonDocument<512> doc;
    assert(!deserializeJson(doc, static_cast<const char *>(out)));
    assert(doc["id"] == 3 && doc["method"] == "mining.submit" && doc["params"].size() == 5);
    assert(doc["params"][0] == user && doc["params"][1] == "Q6b134b7456c08801");
    assert(doc["params"][2] == "0200000000000000" && doc["params"][3] == "000000000b4b136b");
    assert(doc["params"][4] == "fe805557e9603579");
    assert(!s.submit(user, share, out, sizeof(out)) && s.awaitingShare());
    assert(feed(lines, s, notify) == Event::JobReceived);
    assert(feed(lines, s, R"({"id":99,"result":true})") == Event::None && s.awaitingShare());
    const char *reply = accept ? R"({"id":3,"result":true,"error":null})"
                               : R"({"id":3,"result":false,"error":[21,"stale-work"]})";
    assert(feed(lines, s, reply) == (accept ? Event::Accepted : Event::Rejected));
    assert(!s.awaitingShare() && feed(lines, s, reply) == Event::None);
    assert(!s.submit(user, share, out, sizeof(out))); // old job
    Session reconnect;
    assert(!reconnect.ready() && feed(lines, reconnect, reply) == Event::None);
}

void coreVector()
{
    // RATUM core/tests/data/block_header_v2.json, profile_0_time_offset.
    Job job;
    job.parent = bytes<32>("000000000000943aff74219e1f45899abfdf536373c0f2fc92e6fe58335cd0ad");
    job.h2 = bytes<32>("ab5becb2336a3701557b0f6e33de39bd333072b8494c7c60952a8e8a636565e3");
    job.time = bytes<8>("58020000efcdab89");
    auto header = makeHeader(job, bytes<8>("ffeeddccbbaa9988"), bytes<8>("7766554433221100"));
    auto nonce = bytes<8>("0df0ad0b44332211");
    memcpy(header.data() + 32, nonce.data(), 8);
    assert(header == bytes<80>("000000000000943aff74219e1f45899abfdf536373c0f2fc92e6fe58335cd0ad0df0ad0b4433221158020000efcdab897e6326906eaa52fe59e03a14f1dfb8dd5d6e78497e56a8a6e4f4fb4d385e43db"));
    assert(hashHeader(header) == bytes<32>("4b495dcf05d70a49785b799b22284fbcd9dd1209237c53c87e4674b15587d704"));

    Hash boundary = shareTarget(1), higher = boundary, lower = boundary;
    higher.back() = 1;
    lower[3] = 0;
    lower[4] = 0xff;
    assert(meetsTarget(boundary, boundary) && meetsTarget(lower, boundary));
    assert(!meetsTarget(higher, boundary));
    assert(hashDifficulty(boundary) == 1);

    // Force a hit each iteration to observe the exact last and first counters on rollover.
    job.target.fill(0xff);
    Search search;
    search.start(job, {}, 7, UINT64_MAX);
    Hash best = job.target;
    Share share;
    bool found;
    assert(search.scan(2, best, share, found) == 1 && found);
    assert(share.nonce == littleEndian(UINT64_MAX) && share.extra2 == littleEndian(7));
    assert(search.scan(2, best, share, found) == 1 && found);
    assert(share.nonce == littleEndian(0) && share.extra2 == littleEndian(8));
    assert(search.nextExtra2() == 9);
}

void framingAndErrors()
{
    Session s;
    Lines lines;
    assert(feed(lines, s, diff) == Event::None);
    assert(feed(lines, s, replace(sub, ",8]", ",4]")) == Event::Disconnect);
    assert(feed(lines, s, replace(notify, "\"\",[]", "\"\",[\"ab\"]")) == Event::Disconnect);
    assert(feed(lines, s, replace(notify, "744b136b00000000", "744b136b")) == Event::Disconnect);
    assert(feed(lines, s, replace(notify, "deacd1", "zzacd1")) == Event::Disconnect);
    assert(feed(lines, s, replace(diff, "16384", "0")) == Event::Disconnect);
    assert(feed(lines, s, replace(auth, "true", "false")) == Event::Disconnect);
    assert(!s.ready());
    assert(lines.push('\0', s) == Event::Disconnect);
    for (int i = 0; i < 1023; ++i) assert(lines.push(' ', s) == Event::None);
    assert(lines.push('x', s) == Event::Disconnect);
}

int main()
{
    coreVector();
    production();
    winningSubmit(true);
    winningSubmit(false);
    framingAndErrors();
    puts("PASS: RATUM profile 0, public gateway capture, mainnet winning submit, session and rollover");
}
