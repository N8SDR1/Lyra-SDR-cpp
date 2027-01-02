// Lyra — spots a TCI program that keyed the radio and then froze.
//
// A frozen program keeps its connection open, so nothing else notices.  Lyra
// pings it; a healthy program answers by itself.  Only a program that HAS
// answered a ping before counts as frozen when it goes quiet: one that never
// answers pings cannot be judged and is left alone (the TX timeout covers it).
//
// Pure logic, no Qt, so it can be tested alone.  One thread only.
#pragma once

#include <map>

namespace lyra::tci {

class TciKeyWatch {
public:
    static constexpr int kMinS = 15, kMaxS = 30, kDefaultS = 15;
    static constexpr int kTickMs = 1000;

    void heard(const void *who, long long nowMs)    { seen_[who].lastMs = nowMs; }
    void answered(const void *who, long long nowMs) { seen_[who] = {nowMs, true}; }
    void forget(const void *who)                    { seen_.erase(who); }
    void clear()                                    { seen_.clear(); }

    // Call about every kTickMs.  `who` = the program holding transmit, or
    // null.  True = it has been silent for limitS seconds: drop it.
    bool tick(const void *who, int limitS, long long nowMs) {
        // If Lyra itself was held up, the answers are still waiting to be
        // read: start counting again instead of blaming the program.
        const bool heldUp = lastTickMs_ >= 0 && nowMs - lastTickMs_ > 3 * kTickMs;
        const bool newOwner = who != owner_;
        lastTickMs_ = nowMs;
        owner_ = who;
        if (!who) return false;
        auto it = seen_.find(who);
        if (it == seen_.end() || !it->second.answers) return false;
        if (heldUp || newOwner) { it->second.lastMs = nowMs; return false; }
        return nowMs - it->second.lastMs >= 1000LL * limitS;
    }

private:
    struct Seen { long long lastMs = 0; bool answers = false; };
    std::map<const void *, Seen> seen_;
    const void *owner_ = nullptr;
    long long   lastTickMs_ = -1;
};

}  // namespace lyra::tci
