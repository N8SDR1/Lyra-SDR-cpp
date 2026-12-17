#include "P2TxCmaster.h"

#include "P2TxFifo.h"
#include "wire/CMaster.h"
#include "wire/CmBuffs.h"
#include "wire/ObBuffs.h"
#include "wire/cmsetup.h"
#include "wire/wdspcalls.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <mutex>
#include <chrono>
#include <QSettings>

namespace lyra::wire {

// Defined in CMaster.cpp (Lyra-native): narrow reconfigure of the TX
// channel's DUC output rate + output-stage block sizes, WITHOUT touching the
// RX-audio AAMixer (the full reference SetXmtrChannelOutrate would clobber
// the shared channel's TX-monitor mixer state).  SetOutputSamplerate inside
// it also re-points CFIR's rate.
void SetXmtrDucOutrate(int xmtr_id, int rate);

namespace {
std::atomic_bool active{false};
std::atomic_bool channelRunning{false};
std::mutex stateMutex;
// Diagnostic: peak |I|,|Q| of the last block actually pushed to the DUC
// FIFO (== what putSample24 packs on the wire).  Surfaced on-screen (the
// file log is dead) so a low-power bench can tell "DSP output is short"
// from "drive byte / radio is short".  ~1.0 = full-scale IQ.
std::atomic<double> lastPeak{0.0};

// Key-edge envelope for the P2 DUC stream (P2 only).  The shared TXA
// channel runs for the life of the P2 transport, so the per-key channel
// stop that gives HL2 its down-slew never happens here.  Without this a
// steady carrier (Tune, 2-tone) was cut at full level when transmit
// dropped, with ~30 ms of carrier still queued for the radio, and an
// external amplifier saw its key line drop with RF present.
// fadePos runs 0..1; gain = sin^2(pi/2 * fadePos), a raised-cosine edge.
// fadeDir: +1 ramping up / holding unity, -1 ramping down / holding zero.
// Read and written only under stateMutex (outbound thread) except the
// atomics, which the key sequencer sets.
constexpr int kFadeSamples = P2TxFifo::kSampleRateHz / 100;   // 10 ms
std::atomic<int> fadeDir{+1};
std::atomic<bool> fadeSnapZero{false};
std::atomic<bool> fadeSnapUnity{false};
double fadePos = 1.0;
// True between a key-down fade-up and the key-up fade-down.  A re-prime
// while keyed resumes at full level; in receive the stream holds silence.
std::atomic<bool> keyedLevel{false};
// Post-key-down output hold, in DUC (192 kHz) samples still to hold at
// silence.  Armed at a voice key-down; counted down by the outbound
// thread; cleared by a key-up.
std::atomic<long long> holdLeft{0};
// Radio-mic gate: flush request + steady-clock end of the mic hold (us).
std::atomic<bool> micFlushReq{false};
std::atomic<long long> micHoldUntilUs{0};
std::atomic<int> micHoldMs{-1};   // -1 = not loaded from settings yet

long long nowUs() {
    return std::chrono::duration_cast<std::chrono::microseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}

void p2TxCmasterOutbound(int id, int nsamples, double *iq) noexcept {
    if (id != 1 || nsamples <= 0 || !iq || !p2TxInputEnabled())
        return;

    // The shared TXA channel is raised to the 192 kHz P2 DUC output rate on
    // activate (SetXmtrDucOutrate), so WDSP's own output resampler now emits
    // native 192 kHz IQ here — feed it straight to the DUC FIFO, no external
    // resample.  CFIR (enabled at 192 kHz) has already pre-corrected the
    // radio's DUC CIC interpolator droop.  The FIFO absorbs the block-size
    // vs 240-sample P2 packet mismatch.
    if (static_cast<std::size_t>(nsamples) > P2TxFifo::kCapacitySamples)
        return;

    std::lock_guard<std::mutex> lock(stateMutex);
    if (!active.load(std::memory_order_acquire))
        return;
    if (fadeSnapZero.exchange(false, std::memory_order_acq_rel))
        fadePos = 0.0;
    if (fadeSnapUnity.exchange(false, std::memory_order_acq_rel))
        fadePos = 1.0;
    int dir = fadeDir.load(std::memory_order_acquire);
    if (holdLeft.load(std::memory_order_acquire) > 0) {
        // Audio from before the key is still draining out of the transmit
        // DSP: keep the stream at silence until it has passed.
        holdLeft.fetch_sub(nsamples, std::memory_order_acq_rel);
        dir = -1;
    }
    const double *src = iq;
    static thread_local std::array<double, 2 * P2TxFifo::kCapacitySamples> buf;
    if (!(dir > 0 && fadePos >= 1.0)) {
        // Fading or held at zero: scale a copy, leave WDSP's buffer alone.
        constexpr double kStep = 1.0 / kFadeSamples;
        constexpr double kHalfPi = 1.57079632679489661923;
        for (int n = 0; n < nsamples; ++n) {
            fadePos = std::clamp(fadePos + (dir > 0 ? kStep : -kStep), 0.0, 1.0);
            const double sv = std::sin(kHalfPi * fadePos);
            const double g = sv * sv;
            const std::size_t k = 2 * static_cast<std::size_t>(n);
            buf[k] = iq[k] * g;
            buf[k + 1] = iq[k + 1] * g;
        }
        src = buf.data();
    }
    double pk = 0.0;
    for (int n = 0; n < 2 * nsamples; ++n)
        pk = std::max(pk, std::fabs(src[static_cast<std::size_t>(n)]));
    lastPeak.store(pk, std::memory_order_relaxed);
    p2TxInputFifo().pushInterleaved(src, static_cast<std::size_t>(nsamples));
}
}

bool activateP2TxCmasterProducer() {
    if (active.load(std::memory_order_acquire))
        return true;
    if (!pcm || !pcm->xmtr[0].pilv || !SetOutputSamplerate || !SetTXACFIRRun)
        return false;

    {
        std::lock_guard<std::mutex> lock(stateMutex);
        // Raise the shared TXA channel to the 192 kHz P2 DUC output rate.
        // WDSP's own output resampler (96→192 kHz) now produces the DUC
        // stream natively — no external resampler.  The channel is restored
        // to the P1/HL2 48 kHz rate on deactivate.
        SetXmtrDucOutrate(0, P2TxFifo::kSampleRateHz);
        p2TxInputFifo().reset();
        // Start in receive: silence until the first key fades up.
        keyedLevel.store(false, std::memory_order_release);
        fadeDir.store(-1, std::memory_order_release);
        fadeSnapZero.store(false, std::memory_order_release);
        fadeSnapUnity.store(false, std::memory_order_release);
        fadePos = 0.0;
        active.store(true, std::memory_order_release);
        setP2TxInputEnabled(true);
    }
    SendpOutboundTx(&p2TxCmasterOutbound);
    // Enable the compensating FIR — valid only at the DUC output rate, where
    // it pre-corrects the radio's DUC CIC interpolator droop (reference:
    // Thetis/deskHPSDR run CFIR ON for Protocol 2, OFF for Protocol 1).
    // Restored to off (the P1 default) on deactivate.
    SetTXACFIRRun(chid(1, 0), 1);
    return true;
}

void deactivateP2TxCmasterProducer() {
    if (!active.load(std::memory_order_acquire))
        return;

    // Stop the TXA channel while the seam is still active (its output still
    // routes to the P2 FIFO) so we never leave the shared channel running
    // for a later P1 transmit.  Idempotent if the transport already stopped it.
    setP2TxCmasterChannelRunning(false);
    // Stop accepting and restore P1 before releasing state.
    setP2TxInputEnabled(false);
    // Restore the compensating FIR to off (the P1 default) and the shared
    // TXA channel to the P1/HL2 48 kHz output rate, so a later P1/HL2
    // transmit on the same channel is byte-identical to before.
    if (SetTXACFIRRun)
        SetTXACFIRRun(chid(1, 0), 0);
    SetXmtrDucOutrate(0, 48'000);
    if (pcm && pcm->xmtr[0].pilv)
        SendpOutboundTx(&OutBound);
    {
        std::lock_guard<std::mutex> lock(stateMutex);
        active.store(false, std::memory_order_release);
    }
    p2TxInputFifo().reset();
}

double p2TxCmasterLastPeak() {
    return lastPeak.load(std::memory_order_relaxed);
}

void p2TxCmasterResetPeak() {
    lastPeak.store(0.0, std::memory_order_relaxed);
}

void reassertP2TxCmasterProducer() {
    if (!active.load(std::memory_order_acquire))
        return;
    if (!pcm || !pcm->xmtr[0].pilv || !SetTXACFIRRun || !SetChannelState)
        return;
    // Do not call SetXmtrDucOutrate here. It reallocates WDSP resamplers
    // while fexchange0 can still be in flight; that is one path to a
    // running TXA that emits zeros (relay clicks, 0 W) after a re-prime.
    SendpOutboundTx(&p2TxCmasterOutbound);
    setP2TxInputEnabled(true);
    // In receive hold the stream at silence; if a key is in progress,
    // resume at full level so the over is not left silent.
    if (keyedLevel.load(std::memory_order_acquire))
        p2TxCmasterUnity();
    else
        p2TxCmasterHoldZero();
    SetTXACFIRRun(chid(1, 0), 1);
    SetChannelState(chid(1, 0), 1, 0);
    channelRunning.store(true, std::memory_order_release);
}

bool feedP2TxCmasterInput(const double *iq, int samples) {
    if (!active.load(std::memory_order_acquire) || !pcm || !iq ||
        samples <= 0)
        return false;

    // Inbound's historical API predates const-correctness. It copies the
    // block into stream 1's CMB ring and does not modify caller storage.
    Inbound(inid(1, 0), samples, const_cast<double *>(iq));
    return true;
}

void p2TxCmasterHoldZero() {
    fadeDir.store(-1, std::memory_order_release);
    fadeSnapUnity.store(false, std::memory_order_release);
    fadeSnapZero.store(true, std::memory_order_release);
}

void p2TxCmasterFade(bool up) {
    if (!up) {
        holdLeft.store(0, std::memory_order_release);
        micHoldUntilUs.store(0, std::memory_order_release);
    }
    keyedLevel.store(up, std::memory_order_release);
    fadeDir.store(up ? +1 : -1, std::memory_order_release);
}

void p2TxCmasterVoiceKeydown(int holdMs) {
    holdLeft.store(static_cast<long long>(std::max(0, holdMs))
                       * P2TxFifo::kSampleRateHz / 1000,
                   std::memory_order_release);
    micFlushReq.store(true, std::memory_order_release);
    const int gate = p2TxMicHoldMs();
    micHoldUntilUs.store(gate > 0 ? nowUs() + 1000LL * gate : 0,
                         std::memory_order_release);
}

int p2TxMicHoldMs() {
    int v = micHoldMs.load(std::memory_order_acquire);
    if (v < 0) {
        v = std::clamp(QSettings().value(
                QStringLiteral("tx/p2MicHoldMs"), 0).toInt(), 0, 1000);
        micHoldMs.store(v, std::memory_order_release);
    }
    return v;
}

void setP2TxMicHoldMs(int ms) {
    ms = std::clamp(ms, 0, 1000);
    micHoldMs.store(ms, std::memory_order_release);
    QSettings().setValue(QStringLiteral("tx/p2MicHoldMs"), ms);
}

bool p2TxTakeMicFlush() {
    return micFlushReq.exchange(false, std::memory_order_acq_rel);
}

bool p2TxMicHeld() {
    const long long until = micHoldUntilUs.load(std::memory_order_acquire);
    return until != 0 && nowUs() < until;
}

void p2TxCmasterUnity() {
    fadeDir.store(+1, std::memory_order_release);
    fadeSnapZero.store(false, std::memory_order_release);
    fadeSnapUnity.store(true, std::memory_order_release);
}

int p2TxCmasterKeyupDrainMs() {
    if (!active.load(std::memory_order_acquire))
        return 0;
    // Fade length + what is already queued for the writer, plus margin for
    // the radio's own DUC buffer and packet transit.
    const std::size_t queued = p2TxInputFifo().size();
    const int queuedMs = static_cast<int>(
        (queued * 1000 + P2TxFifo::kSampleRateHz - 1) / P2TxFifo::kSampleRateHz);
    return 10 + queuedMs + 15;
}

bool p2TxCmasterProducerActive() {
    return active.load(std::memory_order_acquire);
}

void setP2TxCmasterChannelRunning(bool on) {
    // Only run the channel while the outbound seam is active, so its ILV
    // output routes to the P2 DUC FIFO (p2TxCmasterOutbound), never the P1
    // EP2 path (OutBound).  Stop is always honoured.
    const bool want = on && active.load(std::memory_order_acquire);
    if (channelRunning.load(std::memory_order_acquire) == want)
        return;
    if (!SetChannelState)
        return;
    // start: state=1 (run), non-blocking up-ramp.
    // stop:  state=0 (off),  dmode=0 non-blocking — this runs on the pump's
    //        own thread at transport teardown, so a blocking down-ramp flush
    //        (dmode=1) could self-deadlock waiting on input the stopped pump
    //        no longer feeds; RF is already MOX-gated off, so no on-air click.
    SetChannelState(chid(1, 0), want ? 1 : 0, 0);
    channelRunning.store(want, std::memory_order_release);
}

} // namespace lyra::wire
