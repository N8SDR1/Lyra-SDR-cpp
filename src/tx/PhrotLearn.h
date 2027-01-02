// Lyra — "Learn my voice" for the TX phase rotator.
//
// Listens to the operator's own voice where it enters the transmitter and
// finds the rotator frequency that packs the most average power under the
// same peak.  The whole range is tried on one recording, so a small second
// dip cannot trap it.  Nothing has to be transmitted: the TX audio runs in
// receive as well.
//
// PhrotCapture: one writer (the TX pump thread), one owner (the UI thread).
// learnPhrot(): plain maths, run on a worker thread.  Qt-free.
#pragma once

#include <atomic>
#include <mutex>
#include <vector>

namespace lyra::tx {

// Below 100 Hz the rotator smears the low voice over tens of milliseconds.
inline constexpr double kPhrotMinHz     = 100.0;
inline constexpr double kPhrotMaxHz     = 2000.0;
inline constexpr double kPhrotDefaultHz = 338.0;   // the engine's own start value
inline constexpr int    kPhrotStages    = 8;       // as the engine creates it

class PhrotCapture {
public:
    static constexpr int kRate          = 48000;
    static constexpr int kSpeechSeconds = 45;

    void start();                          // clears and begins
    std::vector<float> stop();             // ends, hands the speech over
    bool running() const noexcept { return on_.load(std::memory_order_acquire); }
    // Interleaved {I, Q} block; the transmitter uses I.  Read only.
    void feed(const double *iq, int n) noexcept;

    double speechSeconds() const noexcept { return speech_.load(std::memory_order_relaxed) / double(kRate); }
    bool   full() const noexcept { return speechSeconds() >= kSpeechSeconds; }
    double level() const noexcept { return level_.load(std::memory_order_relaxed); }   // 0..1 peak
    bool   clipped() const noexcept { return clipped_.load(std::memory_order_relaxed); }
    unsigned blocks() const noexcept { return blocks_.load(std::memory_order_relaxed); }

private:
    static constexpr int kBlock = 480;     // 10 ms
    std::mutex           m_;               // the pump only ever tries it
    std::vector<float>   kept_;
    float                block_[kBlock] = {};
    int                  fill_ = 0, tail_ = 0;
    double               loud_ = 0.0;
    std::atomic<bool>     on_{false}, clipped_{false};
    std::atomic<int>      speech_{0};
    std::atomic<double>   level_{0.0};
    std::atomic<unsigned> blocks_{0};
};

PhrotCapture &phrotCapture();

struct PhrotShape {
    double crestDb = 0.0;      // peak over average, short term; lower = more talk power
    double uneven  = 0.0;      // 0 = top and bottom alike, 1 = all on one side
};

struct PhrotResult {
    bool       ok = false;     // false = not enough speech, or cancelled
    double     bestHz = 0.0;
    PhrotShape now, best;
    std::vector<float> nowWave, bestWave;    // the same typical moment, for the picture
    double gainDb() const { return now.crestDb - best.crestDb; }
};

// The TX filter edges: only what goes on the air should count.
struct PhrotBand { double lowHz = 50.0, highHz = 4000.0; };

// One setting, measured.  hz <= 0 = rotator off.
PhrotShape measurePhrot(const std::vector<float> &voice, double rate, double hz,
                        PhrotBand band = {});

// nowHz = the setting in use (<= 0 = off).
PhrotResult learnPhrot(const std::vector<float> &voice, double rate, double nowHz,
                       PhrotBand band = {}, const std::atomic<bool> *cancel = nullptr);

} // namespace lyra::tx
