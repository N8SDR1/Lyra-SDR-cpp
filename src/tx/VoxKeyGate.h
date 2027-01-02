// Lyra — who holds the key, seen from VOX.
//
// VoxDetector says whether there is speech.  This decides whether VOX may
// press or release the key.  Pure logic, no Qt, so it can be tested alone.
//
//   - VOX presses only when nobody else asks for transmit, and releases
//     only a key it pressed itself.
//   - If its key is taken away (you press MOX, a timeout, an SWR cut, a
//     refused key), or somebody else was transmitting while you spoke, VOX
//     waits for a pause in speech before it may press again.
#pragma once

namespace lyra::tx {

class VoxKeyGate {
public:
    enum class Act { None, Press, Release };

    // want      speech detected (VoxDetector)
    // requested transmit is asked for, by anyone
    // byVox     ... and the last request came from VOX
    // onAir     the radio is still keyed (it lags the request)
    Act tick(bool want, bool requested, bool byVox, bool onAir) noexcept {
        if (owns_ && !(requested && byVox)) {
            owns_ = false;
            wait_ = true;
        } else if (!owns_ && requested) {
            wait_ = true;
        }
        if (!want) {
            wait_ = false;
            if (owns_) {
                owns_ = false;
                return Act::Release;
            }
            return Act::None;
        }
        if (!owns_ && !wait_ && !requested && !onAir) {
            owns_ = true;
            return Act::Press;
        }
        return Act::None;
    }

    bool owns() const noexcept { return owns_; }
    void reset() noexcept { owns_ = false; wait_ = false; }

private:
    bool owns_ = false;
    bool wait_ = false;
};

}  // namespace lyra::tx
