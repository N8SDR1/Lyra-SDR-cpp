// Lyra-cpp — #89 Voice keyer / clip playback-OTA: the injector core.
//
// Design: docs/architecture/voice_keyer_design.md (Build 1, Stage A).
//
// Reference: openHPSDR Thetis Console/clsAudioRecordPlayback.cs plays a
// recorded clip back at the MIC INPUT with MOX asserted (MoxOnPlayback), so
// the clip flows the full TX DSP chain exactly like live mic audio — which
// is why PureSignal survives.  Lyra does the same: this player is a TX-audio
// SOURCE that feeds the mic-input funnel (the point Hl2Ep6MicSource::Consumer
// hands 48 kHz mono {I=sample, Q=0} pairs to the TX DSP), so the clip runs
// EQ/Comp/Combinator/PHROT/Leveler/ALC/modulator and PS taps it post-gain.
//
// This class (Stage A) is the PLAYER core only — record lands in Stages B/C.
// It is deliberately Qt-free and DSP-free with injected seams so it unit-
// tests without hardware / WDSP / Qt:
//   * KeyFn      — real impl calls HL2Stream::requestMox(on, PttSource::Keyer)
//   * BlockedFn  — real impl reads HL2Stream::pttSource() to honour own-key
//                  discipline (never override a Manual / HwPtt key).
//
// PULL model (no new timer, no cadence risk): the mic-input injection adapter
// asks the player for the next block each TX tick while a clip is playing,
// feeding clip samples INSTEAD of live mic.  Reuses the existing 48 kHz EP2
// pump cadence.
//
// SAFETY (see the design doc §5): this player only produces AUDIO.  It cannot
// bypass the modulator — the ALC limiter + TX bandpass live inside WDSP TXA
// (downstream), always on.  Own-key discipline: OTA keys via PttSource::Keyer
// and releases ONLY its own key; a manual key or stop() aborts.  IDs / TX-
// timeout are enforced by the FSM the KeyFn funnels through.

#pragma once

#include <atomic>
#include <cstddef>
#include <functional>
#include <memory>
#include <mutex>
#include <vector>

namespace lyra::tx {

class ClipRecorderPlayer {
public:
    // Options locked at play() time.
    struct PlayOptions {
        bool   ota       = true;   // true = Transmit (assert MOX via KeyFn);
                                   // false = Review (local monitor, no key).
        bool   bypassDsp = false;  // Carried on the active clip for the
                                   // injection adapter to consult (Stage B
                                   // routes it to the TX-DSP bypass); the
                                   // player itself does not process audio.
        int    leadSamples = 0;    // silence after the radio is keyed, before
                                   // the clip (the transmitter settles)
        int    tailSamples = 0;    // silence after the clip, still keyed (the
                                   // clip's end is still inside the TX DSP)
        double gainLin   = 1.0;    // Linear gain applied to played samples,
                                   // ahead of the modulator (ALC still caps).
    };

    // Keying seam.  on=true → assert the key (PttSource::Keyer); on=false →
    // release it.  Called OUTSIDE the internal mutex.
    using KeyFn = std::function<void(bool on)>;
    // Own-key guard.  Returns true if a HIGHER-priority source (Manual /
    // HwPtt) currently owns the key, in which case the keyer must not play /
    // must abort.  May be empty (treated as "not blocked").
    using BlockedFn = std::function<bool()>;

    // True while the radio really transmits.  Optional.  With it, a clip
    // waits for the transmitter, gives up if it never comes, ends when
    // transmit is dropped by anything else (SWR cut, timeout, MOX off), and
    // keeps the live mic out until the radio is back in receive.
    using OnAirFn = std::function<bool()>;

    ClipRecorderPlayer() = default;

    void setOnAirFn(OnAirFn f) { std::lock_guard<std::mutex> lk(mtx_); onAirFn_ = std::move(f); }
    // Blocks asked for so far: if this stands still while playing, nothing
    // is taking the clip.
    unsigned pulls() const noexcept { return pulls_.load(std::memory_order_relaxed); }

    void setKeyFn(KeyFn fn)        { std::lock_guard<std::mutex> lk(mtx_); keyFn_ = std::move(fn); }
    void setBlockedFn(BlockedFn f) { std::lock_guard<std::mutex> lk(mtx_); blockedFn_ = std::move(f); }

    // Begin playing a mono 48 kHz clip.  Returns false (no-op) if a clip is
    // already playing, `mono` is null/empty, or (OTA) a higher-priority
    // source owns the key.  On OTA it asserts the key immediately; samples
    // then flow as fillBlock() is pumped.
    bool play(std::shared_ptr<const std::vector<float>> mono, PlayOptions opt);

    // Abort/stop: releases our key if held, goes Idle.  Idempotent + safe
    // from any thread.
    void stop();

    // Live playback gain (linear) — fillBlock reads this EACH block, so the
    // operator can ride the level up/down DURING an OTA transmission (not just
    // at play() time).  play() seeds it from PlayOptions::gainLin.  Lock-free.
    void setGain(double lin) { gainLin_.store(lin, std::memory_order_relaxed); }

    bool playing() const { std::lock_guard<std::mutex> lk(mtx_); return state_ != State::Idle; }
    // Lock-free "a clip is active" hint for the TX-funnel injection adapter's
    // hot path (Ep6 thread): lets it skip the mutex + fillBlock() entirely on
    // every datagram while idle (the common case).  Authoritative state is
    // still state_ (mutex-guarded); this only gates whether fillBlock is worth
    // calling.  True while Playing OR Draining, false when Idle.
    bool active() const noexcept { return active_.load(std::memory_order_acquire); }
    // True while we hold the wire key (OTA transmit in progress).
    bool keyed()   const { std::lock_guard<std::mutex> lk(mtx_); return keyHeld_; }
    // Playback position in [0, 1]; 0 when idle.
    double progress() const;
    // The bypass flag of the clip currently playing (for the injection
    // adapter to route to the TX-DSP bypass).  false when idle.
    bool activeBypassDsp() const { std::lock_guard<std::mutex> lk(mtx_); return state_ != State::Idle && opt_.bypassDsp; }

    // ── TX-funnel producer hook (pull) ──
    // Called by the mic-input injection adapter each TX tick WHILE playing.
    // Fills `n_pairs` interleaved {I = sample*gain, Q = 0.0} doubles from the
    // clip (matches Hl2Ep6MicSource::Consumer shape).  Returns true while the
    // player is still active (clip audio or the post-clip silence drain that
    // lets the FSM keyup fade ride silence, not a chop / not live mic); when
    // the drain completes it goes Idle and returns false (adapter reverts to
    // live mic).  On clip-exhaustion it requests keyup (KeyFn(false)) once.
    bool fillBlock(int n_pairs, double *out_iq_pairs);

    static constexpr int sampleRate() { return 48000; }
    // Silence tail fed after the clip ends, covering the FSM keyup fade so it
    // rides silence instead of chopping the clip or leaking live mic.
    // ~60 ms @ 48 kHz — comfortably past MoxEdgeFade's ~50 ms fade + settle.
    static constexpr int kDrainTailSamples = 48000 * 60 / 1000;

private:
    enum class State { Idle, Playing, Tail, Draining };
    static constexpr int kWaitMaxSamples  = 48000 * 2;   // for the transmitter
    static constexpr int kDrainMaxSamples = 48000 * 2;   // for receive

    void toIdle_locked_();

    mutable std::mutex mtx_;
    State       state_ = State::Idle;
    std::shared_ptr<const std::vector<float>> clip_;
    std::size_t pos_        = 0;    // next clip sample index
    std::size_t waited_     = 0;    // samples spent waiting to be on the air
    std::size_t drained_    = 0;    // samples spent in Draining
    int         leadLeft_   = 0;
    int         tailLeft_   = 0;
    bool        onAir_      = false;    // was on the air during this clip
    std::atomic<unsigned> pulls_{0};
    OnAirFn     onAirFn_;
    std::size_t drainLeft_  = 0;    // silence samples remaining in the drain
    PlayOptions opt_{};
    bool        keyHeld_ = false;
    std::atomic<bool>   active_{false};   // Playing || Draining (lock-free hint)
    std::atomic<double> gainLin_{1.0};    // live playback gain (rideable during OTA)
    KeyFn       keyFn_;
    BlockedFn   blockedFn_;
};

} // namespace lyra::tx
