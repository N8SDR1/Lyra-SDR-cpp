// Lyra — a paddle in a Protocol 2 radio's key jack.
//
// The radio makes the dits and dahs itself.  It reports three bits: PTT
// (also up while its keyer is sending, through the hang time), dot and dash.
// This turns them into "transmit" / "receive" for Lyra's normal MOX path, so
// TX Inhibit, the TX timeout and SWR protection cover the paddle too.
//
// Pure logic, no Qt, so it can be tested alone.
#pragma once

namespace lyra::tx {

class PaddleKey {
public:
    enum class Act { None, Press, Release };
    struct Out {
        Act  act = Act::None;
        bool touched = false;   // a paddle was just pressed
    };

    // bits: 1 = PTT, 2 = dot, 4 = dash.  A foot switch raises PTT too; alone
    // it counts only when hardware PTT is allowed, or after a recent paddle.
    // A Brick3 reports PTT about 10 ms BEFORE the dot or dash that caused it,
    // so a paddle that follows while PTT is up counts as well.
    Out tick(int bits, bool keyerOn, bool hwPttAllowed, long long nowMs) noexcept {
        Out o;
        if (last_ < 0) {        // first report: what is already up is no press
            last_ = bits;
            return o;
        }
        const int up   = bits & ~last_;
        const int down = last_ & ~bits;
        last_ = bits;
        if (bits & 6) { seen_ = true; seenMs_ = nowMs; }
        o.touched = (up & 6) != 0;
        const bool recent = seen_ && nowMs - seenMs_ < 1500;
        const bool pttEdge = (up & 1) && (hwPttAllowed || recent);
        const bool paddle  = o.touched && (bits & 1);
        if (keyerOn && !ours_ && (pttEdge || paddle)) {
            ours_ = true;
            o.act = Act::Press;
        } else if (ours_ && ((down & 1) || !keyerOn)) {
            ours_ = false;
            o.act = Act::Release;
        }
        return o;
    }

    void reset() noexcept { *this = PaddleKey{}; }

private:
    int       last_ = -1;
    bool      seen_ = false;
    long long seenMs_ = 0;
    bool      ours_ = false;
};

}  // namespace lyra::tx
