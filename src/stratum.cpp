#include "stratum.h"
#include "version.h"
#include <ArduinoJson.h>
#include <cstring>

namespace xbt {
namespace {
const char *stringValue(JsonVariantConst v)
{
    JsonString s = v.as<JsonString>();
    return s && strlen(s.c_str()) == s.size() ? s.c_str() : nullptr;
}

bool parseJob(JsonArrayConst p, Job &job)
{
    const char *id = stringValue(p[0]);
    const char *coin = stringValue(p[2]);
    const char *suffix = stringValue(p[3]);
    const char *version = stringValue(p[5]);
    uint8_t bits[4];
    if (p.size() != 9 || !id || !*id || strlen(id) >= sizeof(job.id) ||
        !decodeHex(stringValue(p[1]), job.parent.data(), 32) ||
        !coin || strncmp(coin, "000000", 6) || !decodeHex(coin + 6, job.h2.data(), 32) ||
        !suffix || *suffix || !p[4].is<JsonArrayConst>() || p[4].size() ||
        !version || *version || !decodeHex(stringValue(p[6]), bits, 4) ||
        !decodeHex(stringValue(p[7]), job.time.data(), 8) || !p[8].is<bool>()) return false;
    strcpy(job.id, id);
    return true;
}

// Return one complete, newline-terminated frame or zero. ArduinoJson quotes credentials.
size_t request(uint32_t id, const char *method, const char *const *args, size_t count,
               char *out, size_t capacity)
{
    StaticJsonDocument<384> doc;
    doc["id"] = id;
    doc["method"] = method;
    JsonArray params = doc.createNestedArray("params");
    for (size_t i = 0; i < count; ++i) params.add(args[i]);
    if (doc.overflowed() || measureJson(doc) + 2 > capacity) return 0;
    size_t n = serializeJson(doc, out, capacity);
    out[n++] = '\n';
    out[n] = 0;
    return n;
}
} // namespace

size_t Session::subscribe(char *out, size_t cap) const
{
    const char *args[] = {"PaperclipNerdMiner/" CURRENT_VERSION};
    return request(1, "mining.subscribe", args, 1, out, cap);
}

size_t Session::authorize(const char *user, const char *password, char *out, size_t cap) const
{
    const char *args[] = {user, password};
    return request(2, "mining.authorize", args, 2, out, cap);
}

size_t Session::submit(const char *user, const Share &share, char *out, size_t cap)
{
    if (!ready() || pendingId || strcmp(share.jobId, job.id)) return 0;
    char en2[17], time[17], nonce[17];
    encodeHex(share.extra2.data(), 8, en2);
    encodeHex(share.time.data(), 8, time);
    encodeHex(share.nonce.data(), 8, nonce);
    const char *args[] = {user, share.jobId, en2, time, nonce};
    size_t n = request(nextId, "mining.submit", args, 5, out, cap);
    if (n) {
        pendingId = nextId++;
        if (nextId < 3) nextId = 3;
    }
    return n;
}

void Session::prepare()
{
    if (subscribed && haveJob) search.start(job, extra1, search.nextExtra2(), startNonce);
}

Event Session::receive(const char *line)
{
    StaticJsonDocument<1536> doc;
    if (deserializeJson(doc, line) || !doc.is<JsonObject>()) return Event::Disconnect;
    const char *method = stringValue(doc["method"]);
    if (method) {
        JsonArrayConst p = doc["params"];
        if (!strcmp(method, "mining.set_difficulty")) {
            if (!p[0].is<uint64_t>() || !(difficulty = p[0].as<uint64_t>()))
                return Event::Disconnect;
        } else if (!strcmp(method, "mining.notify")) {
            if (!difficulty || !parseJob(p, job)) return Event::Disconnect;
            // Vardiff applies on the next notify. An old job keeps its original target.
            job.target = shareTarget(difficulty);
            haveJob = true;
            prepare();
            return Event::JobReceived;
        } else if (!strcmp(method, "client.reconnect") || !strcmp(method, "mining.set_extranonce")) {
            return Event::Disconnect;
        }
        return Event::None;
    }

    if (!doc["id"].is<uint32_t>()) return Event::None;
    uint32_t id = doc["id"];
    JsonVariantConst result = doc["result"];
    bool ok = doc["error"].isNull();
    if (id == 1) {
        if (subscribed || !ok || !result.is<JsonArrayConst>() || result.size() != 3 ||
            !result[0].is<JsonArrayConst>() || !result[2].is<unsigned>() ||
            result[2].as<unsigned>() != 8 || !decodeHex(stringValue(result[1]), extra1.data(), 8))
            return Event::Disconnect;
        subscribed = true;
        prepare();
    } else if (id == 2) {
        if (!ok || !result.is<bool>() || !result.as<bool>()) return Event::Disconnect;
        authorized = true;
    } else if (pendingId && id == pendingId) {
        pendingId = 0;
        return ok && result.is<bool>() && result.as<bool>() ? Event::Accepted : Event::Rejected;
    }
    return Event::None;
}

Event Lines::push(char c, Session &session)
{
    if (c == '\n') {
        if (used && data[used - 1] == '\r') --used;
        data[used] = 0;
        bool empty = !used;
        used = 0;
        return empty ? Event::None : session.receive(data);
    }
    if (!c || used >= sizeof(data) - 1) return Event::Disconnect;
    data[used++] = c;
    return Event::None;
}
} // namespace xbt
