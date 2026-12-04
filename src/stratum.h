#pragma once
#include "xbt_work.h"

namespace xbt {
// The network task owns the entire session. At most one share awaits a reply.
enum class Event { None, JobReceived, Accepted, Rejected, Disconnect };

struct Session {
    explicit Session(uint64_t firstExtra2 = 0, uint64_t firstNonce = 0)
        : search(firstExtra2), startNonce(firstNonce) {}
    bool ready() const { return subscribed && authorized && haveJob; }
    Event receive(const char *line);
    size_t subscribe(char *out, size_t capacity) const;
    size_t authorize(const char *user, const char *password, char *out, size_t capacity) const;
    size_t submit(const char *user, const Share &share, char *out, size_t capacity);

    bool awaitingShare() const { return pendingId != 0; }
    Search search;
private:
    const uint64_t startNonce;
    void prepare();
    Job job{};
    Field extra1{};
    uint64_t difficulty = 0;
    bool subscribed = false, authorized = false, haveJob = false;
    uint32_t nextId = 3, pendingId = 0;
};

// A partial TCP line survives across calls. An oversized frame ends the session.
class Lines {
public:
    Event push(char c, Session &session);
private:
    char data[1024];
    size_t used = 0;
};
} // namespace xbt
