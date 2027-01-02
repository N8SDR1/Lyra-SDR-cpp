// Lyra — two-antenna diversity on WDSP's combiner, by hand or automatic.

#pragma once

namespace lyra::dsp {

class WdspNative;

// Host combiner for two converters on one carrier.  create_div leaves
// the rotate at zero and output at 0, so ensure() sets output to "sum"
// and the stored rotate before anything calls setRunning(true).
// Defaults are 0 dB / 0°.  setMix is the operator control.
class DivExt {
public:
    DivExt() = default;
    ~DivExt();
    DivExt(const DivExt &) = delete;
    DivExt &operator=(const DivExt &) = delete;

    bool ensure(WdspNative *wdsp);
    // Path 0 stays identity.  Path 1 is amp = 10^(dB/20), angle in degrees.
    // Safe before ensure(); the DLL call waits until the combiner is open.
    void setMix(double gainDb, double phaseDeg);
    void setRunning(bool on);
    bool running() const { return running_; }
    // s0/s1/out are interleaved I,Q doubles, 2*n each.
    bool process(int n, double *s0, double *s1, double *out);

private:
    void applyRotate();

    WdspNative *wdsp_ = nullptr;
    double gainDb_ = 0.0;
    double phaseDeg_ = 0.0;
    double irot_[2]{1.0, 1.0};
    double qrot_[2]{0.0, 0.0};
    bool open_ = false;
    bool running_ = false;
};

// Automatic diversity: WDSP works out the gain and phase that cancel what
// both antennas hear, and DivExt's combiner uses them in place of the manual
// pair.  Call everything from one thread (the UI); the IQ thread only goes
// through the combiner, whose own lock makes link / unlink safe.
class AutoNull {
public:
    enum State { Off, Acquiring, Nulling, NothingShared, Held, Unacquired,
                 Obscured };
    struct Config {
        bool   on = false;
        int    mode = 0;        // 0 wideband, 1 passband, 2 passband + NNR
        bool   hold = false;
        int    rate = 192000;
        double lo = 0.0, hi = 0.0, shift = 0.0;   // as given to the receiver
        int    nnrSlot = 0;
    };
    struct Status {
        int    state = Off;
        double filterDb = 0.0;  // change inside the filter, negative = quieter
        double gainDb = 0.0;    // what it is using, in the manual controls' terms
        double phaseDeg = 0.0;
        bool   usable = false;  // the second antenna is in the mix
    };
    AutoNull() = default;
    ~AutoNull() { shutdown(); }
    AutoNull(const AutoNull &) = delete;
    AutoNull &operator=(const AutoNull &) = delete;

    static bool available(const WdspNative *wdsp);
    void apply(WdspNative *wdsp, const Config &c);
    void acquire();
    void restart();             // band or antenna change: forget everything
    Status status() const;
    void shutdown();

private:
    WdspNative *wdsp_ = nullptr;
    Config cur_;
    bool   open_ = false;
};

} // namespace lyra::dsp
