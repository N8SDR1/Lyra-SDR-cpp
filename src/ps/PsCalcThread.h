// Host feed into WDSP pscc. WDSP owns the calc thread; this only
// accumulates EP6 DDC0/DDC1 pairs. sip1 is the TX panadapter, not this.

#pragma once

#include <atomic>
#include <mutex>
#include <vector>

namespace lyra::ps {

class PsCalcThread {
public:
    static PsCalcThread &instance();

    void setRun(bool on);
    bool running() const;

    // Interleaved I/Q, spr complex samples each. tx = DDC1, rx = DDC0.
    void feed(int spr, const double *rxDdc0, const double *txDdc1);

    // Last poll window: peak |z| on DDC0/DDC1 and complex-sample count
    // into this feed. n==0 means no host feed (P1 EP6 or P2 IQ pair idle).
    struct FeedDiag {
        float peakDdc0 = 0.f;
        float peakDdc1 = 0.f;
        int   spr      = 0;
    };
    FeedDiag takeFeedDiag();

    // Drives a requested reset through the engine with silent blocks, for
    // when no feedback is arriving (receive, PureSignal switched off, or
    // Protocol 2 between overs). Set reset=1 and runcal=1 first. True once
    // the engine has dropped its correction; false = still finishing a
    // calculation, call again shortly.
    bool pumpReset();

    // App exit: the TX channel is about to be freed. No engine calls after.
    void detachEngine();
    bool detached() const { return detached_.load(std::memory_order_acquire); }

private:
    PsCalcThread() = default;
    std::mutex mu_;
    std::vector<double> tx_;
    std::vector<double> rx_;
    std::atomic<bool> run_{false};
    std::atomic<bool> detached_{false};
    float peakSq0_ = 0.f;
    float peakSq1_ = 0.f;
    int   sprAcc_  = 0;
};

}  // namespace lyra::ps
