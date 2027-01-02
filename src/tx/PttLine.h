// Lyra — the radio's own PTT input (foot switch, hand mic).
//
// The first report after connecting only says how the line stands.  A PTT
// that is already on then (foot on the switch, stuck switch, wiring fault)
// does not transmit: it has to go off and be pressed again.
//
// Pure logic, no Qt, so it can be tested alone.
#pragma once

namespace lyra::tx {

class PttLine {
public:
    enum class Act { None, Press, Release, HeldAtConnect };

    Act tick(bool on) noexcept {
        const int was = last_;
        last_ = on ? 1 : 0;
        if (was < 0) return on ? Act::HeldAtConnect : Act::None;
        if (was == last_) return Act::None;
        return on ? Act::Press : Act::Release;
    }
    void reset() noexcept { last_ = -1; }

private:
    int last_ = -1;   // -1 = nothing reported since connecting
};

}  // namespace lyra::tx
