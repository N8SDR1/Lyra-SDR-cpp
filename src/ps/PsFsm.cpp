#include "ps/PsFsm.h"
#include "ps/PsAutoAtt.h"
#include "ps/PsCalcThread.h"

#include "wire/wdspcalls.h"
#include "wire/P2TxCmaster.h"

#include <QSettings>
#include <QtGlobal>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <vector>

namespace lyra::ps {

namespace {
constexpr int kTxa = 1;
constexpr int kTickMs = 100;          // FB / auto-att check cadence
constexpr int kTicksPerSec = 1000 / kTickMs;

std::atomic<bool> g_diagLog{false};
std::atomic<double> g_holdThreshold{0.04};
std::atomic<bool> g_overdriveWarn{true};
std::atomic<double> g_moxWait{PsTuning{}.moxWaitS};
std::atomic<double> g_calWait{PsTuning{}.calWaitS};
std::atomic<int>    g_ampDelayNs{PsTuning{}.ampDelayNs};
std::atomic<double> g_appliedDelayNs{std::nan("")};
constexpr int kOverdriveHoldTicks = 5 * kTicksPerSec;

double clampHold(double f) {
    // Only the three offered steps; anything else falls back to 0.04.
    if (std::fabs(f - 0.02) < 1e-6) return 0.02;
    if (std::fabs(f - 0.06) < 1e-6) return 0.06;
    return 0.04;
}

// PS-WORKAROUND W1/W2 (docs/architecture/ps_workarounds.md)
void applyHoldThreshold() {
    if (lyra::wire::SetPSDeadlockMinFrac)
        lyra::wire::SetPSDeadlockMinFrac(kTxa, g_holdThreshold.load());
}

int peakToDbfs(float peak, int spr) {
    if (spr <= 0) return -999;
    if (peak <= 1.0e-12f) return -120;
    return static_cast<int>(
        std::lround(20.0 * std::log10(static_cast<double>(peak))));
}
}

PsFsm::PsFsm(QObject *parent) : QObject(parent) {
    g_diagLog.store(QSettings().value(QStringLiteral("ps/diagLog"),
                                      false).toBool());
    g_holdThreshold.store(clampHold(QSettings().value(
        QStringLiteral("ps/holdThreshold"), 0.04).toDouble()));
    g_overdriveWarn.store(QSettings().value(
        QStringLiteral("ps/overdriveWarning"), true).toBool());
    {
        const QSettings s;
        const PsTuning d;
        PsTuning t;
        t.moxWaitS = s.value(QStringLiteral("ps/moxWait"), d.moxWaitS).toDouble();
        t.calWaitS = s.value(QStringLiteral("ps/calWait"), d.calWaitS).toDouble();
        t.ampDelayNs = s.value(QStringLiteral("ps/ampDelayNs"), d.ampDelayNs).toInt();
        t = clampPsTuning(t);
        g_moxWait.store(t.moxWaitS);
        g_calWait.store(t.calWaitS);
        g_ampDelayNs.store(t.ampDelayNs);
    }
    timer_.setInterval(kTickMs);
    connect(&timer_, &QTimer::timeout, this, &PsFsm::onTick);
    connect(&clearTimer_, &QTimer::timeout, this, &PsFsm::clearStep);
}

void PsFsm::setDiagLogEnabled(bool on) {
    if (g_diagLog.exchange(on) == on) return;
    QSettings().setValue(QStringLiteral("ps/diagLog"), on);
    qWarning("[PS] diagnostic log %s", on ? "ON" : "OFF");
}

bool PsFsm::diagLogEnabled() { return g_diagLog.load(); }

void PsFsm::setHoldThreshold(double frac) {
    frac = clampHold(frac);
    if (g_holdThreshold.exchange(frac) == frac) return;
    QSettings().setValue(QStringLiteral("ps/holdThreshold"), frac);
    // Not pushed here: the TX channel may not exist yet. The engine
    // picks it up on the next arm or key-down.
    if (g_diagLog.load())
        qWarning("[PS] correction hold threshold -> %.2f", frac);
}

double PsFsm::holdThreshold() { return g_holdThreshold.load(); }

PsTuning PsFsm::tuning() {
    PsTuning t;
    t.moxWaitS = g_moxWait.load();
    t.calWaitS = g_calWait.load();
    t.ampDelayNs = g_ampDelayNs.load();
    return t;
}

double PsFsm::appliedDelayNs() { return g_appliedDelayNs.load(); }

void PsFsm::setTuning(PsTuning t) {
    t = clampPsTuning(t);
    if (t == tuning()) return;
    g_moxWait.store(t.moxWaitS);
    g_calWait.store(t.calWaitS);
    g_ampDelayNs.store(t.ampDelayNs);
    QSettings s;
    s.setValue(QStringLiteral("ps/moxWait"), t.moxWaitS);
    s.setValue(QStringLiteral("ps/calWait"), t.calWaitS);
    s.setValue(QStringLiteral("ps/ampDelayNs"), t.ampDelayNs);
    // Not pushed here: the TX channel may not exist yet. The tick or the
    // next arm does it.
}

void PsFsm::pushTuning() {
    using namespace lyra::wire;
    const PsTuning t = tuning();
    if (SetPSMoxDelay) SetPSMoxDelay(kTxa, t.moxWaitS);
    if (SetPSLoopDelay) SetPSLoopDelay(kTxa, t.calWaitS);
    if (SetPSTXDelay)
        g_appliedDelayNs.store(SetPSTXDelay(kTxa, t.ampDelayNs * 1e-9) * 1e9);
    pushedTuning_ = t;
    if (g_diagLog.load())
        qWarning("[PS] timing: MOX wait %.1f s, CAL wait %.1f s, amp delay "
                 "%d ns (applied %.0f)", t.moxWaitS, t.calWaitS, t.ampDelayNs,
                 g_appliedDelayNs.load());
}

void PsFsm::setOverdriveWarningEnabled(bool on) {
    if (g_overdriveWarn.exchange(on) == on) return;
    QSettings().setValue(QStringLiteral("ps/overdriveWarning"), on);
}

bool PsFsm::overdriveWarningEnabled() { return g_overdriveWarn.load(); }

bool PsFsm::overdriven() const {
    return overdriveTicks_ > 0 && g_overdriveWarn.load();
}

QVariantList PsFsm::info() const {
    QVariantList out;
    out.reserve(16);
    for (int v : info_)
        out.append(v);
    return out;
}

void PsFsm::setAttnWriter(std::function<void(int)> fn) {
    attnWriter_ = std::move(fn);
}

void PsFsm::setAttnRange(int minDb, int maxDb, int moxSeed) {
    if (maxDb < minDb) return;
    attMinDb_ = minDb;
    attMaxDb_ = maxDb;
    moxSeedAttDb_ = std::clamp(moxSeed, minDb, maxDb);
    lastAttDb_ = std::clamp(lastAttDb_, attMinDb_, attMaxDb_);
}

void PsFsm::restoreLastAtt(int db) {
    lastAttDb_ = std::clamp(db, attMinDb_, attMaxDb_);
}

void PsFsm::writeLastAtt() {
    if (attnWriter_) attnWriter_(lastAttDb_);
}

void PsFsm::setFeedbackRateHz(int hz) {
    if (hz <= 0) return;
    feedbackRateHz_ = hz;
    if (armed_ && !detached_ && lyra::wire::SetPSFeedbackRate) {
        lyra::wire::SetPSFeedbackRate(kTxa, feedbackRateHz_);
        pushTuning();
    }
}

void PsFsm::setArmed(bool on) {
    if (detached_ || armed_ == on) return;
    armed_ = on;
    if (g_diagLog.load())
        qWarning("[PS] %s  hwPeak=%.3f att=%d  engine=%s",
                 on ? "ARMED" : "DISARMED", hwPeak_, lastAttDb_,
                 lyra::wire::ps_engine_classic() ? "classic" : "PS 3.0");
    if (on) pushArm();
    else pushDisarm();
}

void PsFsm::setMox(bool on) {
    if (detached_) return;
    if (g_diagLog.load() && on != mox_)
        qWarning("[PS] MOX %s  att=%d", on ? "on" : "off", lastAttDb_);
    mox_ = on;
    liveFbValid_ = false;
    liveFbHistN_ = 0;
    liveFbAgeTicks_ = 0;
    liveFbFresh_ = false;
    liveOutCount_ = 0;
    moxTicks_ = 0;
    if (on) {
        settleTicks_ = 3;  // let the coupler level settle after keyup
        // Keep last pad (DeskHPSDR per-band ps_tx_att). Do not reseed
        // to 0/31 on every PTT — that dumps FB to 300+ then hunts.
        autoAttState_ = kAttMonitor;
        lastSeenFb_ = -1;
        staleFbTicks_ = 0;
        if (attnWriter_)
            attnWriter_(lastAttDb_);
        emit telemetryChanged();
    } else if (autoAttState_ != kAttMonitor) {
        // Do not leave WDSP latched in reset if PTT dropped mid-sequence.
        resumeAfterReset();
        autoAttState_ = kAttMonitor;
    }
    if (on)
        applyHoldThreshold();
    if (lyra::wire::SetPSMox)
        lyra::wire::SetPSMox(kTxa, on ? 1 : 0);
}

void PsFsm::forgetCorrNumbers() {
    corrValid_ = false;
    ampCompValid_ = false;
    ampCompDb_ = 0.0;
    corrShown_ = {};
}

QVariantList PsFsm::corrNumbers() const {
    if (!corrShown_.valid) return {};
    return {corrShown_.lowDb, corrShown_.midDb,
            corrShown_.lowDeg, corrShown_.midDeg,
            ampCompValid_ ? ampCompDb_ : std::nan("")};
}

void PsFsm::wipeOperatorUi() {
    forgetCorrNumbers();
    correcting_ = false;
    calCount_ = 0;
    fsmState_ = 0;
    feedbackLevel_ = 0;
    maxTx_ = 0.0;
    getPkHold_ = 0.0;
    plotHeld_ = false;
    std::memset(info_, 0, sizeof(info_));
    ampMagX_.clear();
    ampMagY_.clear();
    ampCorrX_.clear();
    ampCorrY_.clear();
    magEwma_.clear();
    corrEwma_.clear();
}

void PsFsm::reset() { doReset("operator"); }

void PsFsm::clearForBandChange() {
    if (armed_) doReset("band change");
}

void PsFsm::detachEngine() {
    detached_ = true;
    clearPending_ = false;
    timer_.stop();
    clearTimer_.stop();
    PsCalcThread::instance().detachEngine();
}

// Take the correction off the transmitter. The engine only acts on a reset
// from inside its sample feed, and only while calibration is running, so
// keep it running and push the reset through; nothing else may write the
// control flags until that is done.
void PsFsm::beginClear() {
    using namespace lyra::wire;
    if (detached_ || !SetPSControl || !SetPSRunCal) return;
    clearPending_ = true;
    autoAttState_ = kAttMonitor;
    clearStep();
    if (clearPending_) clearTimer_.start(25);
}

void PsFsm::clearStep() {
    using namespace lyra::wire;
    if (!clearPending_ || detached_) {
        clearTimer_.stop();
        return;
    }
    SetPSControl(kTxa, 1, 0, 0, 0);
    SetPSRunCal(kTxa, 1);
    if (!PsCalcThread::instance().pumpReset())
        return;   // a calculation is still finishing; try again on the timer
    clearPending_ = false;
    clearTimer_.stop();
    if (g_diagLog.load())
        qWarning("[PS] correction cleared");
    if (armed_) {
        // A calculation that finished meanwhile must not count as new.
        if (GetPSInfo) {
            int live[16] = {};
            GetPSInfo(kTxa, live);
            calBaseline_ = live[5];
        }
        resumeAfterReset();
    } else {
        SetPSRunCal(kTxa, 0);
        SetPSControl(kTxa, 0, 0, 0, 0);
    }
}

void PsFsm::doReset(const char *why) {
    using namespace lyra::wire;
    if (detached_ || !SetPSControl) return;
    // Snapshot WDSP's cumulative cal counter so the operator-facing
    // "cal" starts at 0. info[5] does not go back to 0 on reset.
    if (GetPSInfo) {
        int live[16] = {};
        GetPSInfo(kTxa, live);
        calBaseline_ = live[5];
    }
    if (g_diagLog.load())
        qWarning("[PS] RESET (%s)  att=%d", why, lastAttDb_);
    wipeOperatorUi();
    autoAttState_ = kAttMonitor;
    overdriveTicks_ = 0;
    lastChk6_ = 0;
    lastSeenFb_ = -1;
    staleFbTicks_ = 0;
    waitingNewCal_ = true;
    wipeTicksLeft_ = kTicksPerSec;  // ~1 s — stay blank until a new cal
    emit telemetryChanged();

    beginClear();
}

void PsFsm::resumeAfterReset() {
    using namespace lyra::wire;
    if (detached_ || clearPending_ || !armed_ || !SetPSControl) return;
    SetPSControl(kTxa, 0, 0, 1, 0);
    if (SetPSRunCal)
        SetPSRunCal(kTxa, 1);
}

void PsFsm::setHwPeak(double peak) {
    if (peak < 0.05) peak = 0.05;
    if (peak > 1.0) peak = 1.0;
    hwPeak_ = peak;
    if (!detached_ && lyra::wire::SetPSHWPeak)
        lyra::wire::SetPSHWPeak(kTxa, hwPeak_);
}

void PsFsm::captureGetPk() {
    getPkHold_ = maxTx_;
    emit telemetryChanged();
}

void PsFsm::setPlotHeld(bool on) {
    if (plotHeld_ == on) return;
    plotHeld_ = on;
    emit telemetryChanged();
}

void PsFsm::pushArm() {
    using namespace lyra::wire;
    if (SetPSHWPeak) SetPSHWPeak(kTxa, hwPeak_);
    // Desk sets 0.02 in tolerance mode 2. Engine default is 0.06,
    // which aborts LCOLLECT when the TX replica does not fill the
    // top bucket (Greg's still: D1 ~−18 dB vs SetPk 0.29).
    applyHoldThreshold();
    if (g_diagLog.load()) {
        if (SetPSDeadlockMinFrac)
            qWarning("[PS] deadlock threshold: %.2f (set)",
                     g_holdThreshold.load());
        else
            qWarning("[PS] deadlock threshold: %s",
                     ps_engine_classic()
                         ? "n/a (classic engine)"
                         : "0.06 (engine default, setter missing)");
    }
    if (SetPSFeedbackRate) SetPSFeedbackRate(kTxa, feedbackRateHz_);
    // After the rate: setting the rate rebuilds the delay lines, and WDSP
    // 2.11 loses a negative delay when it does.
    pushTuning();
    beginClear();   // start from no correction; resumes when done
    timer_.start();
}

void PsFsm::pushDisarm() {
    levelLowTicks_ = 0;
    engineFlags_ = 0;
    overdriveStop_.reset();
    timer_.stop();
    beginClear();   // off means off: also removes the learned correction
    forgetCorrNumbers();
    correcting_ = false;
    ddc0Dbfs_ = -999;
    ddc1Dbfs_ = -999;
    feedSpr_ = 0;
    maxTx_ = 0.0;
    std::memset(info_, 0, sizeof(info_));
    ampMagX_.clear();
    ampMagY_.clear();
    ampCorrX_.clear();
    ampCorrY_.clear();
    magEwma_.clear();
    corrEwma_.clear();
    plotHeld_ = false;
    waitingNewCal_ = false;
    wipeTicksLeft_ = 0;
    calBaseline_ = 0;
    lastSeenFb_ = -1;
    overdriveTicks_ = 0;
    lastChk6_ = 0;
    staleFbTicks_ = 0;
    autoAttState_ = kAttMonitor;
    emit telemetryChanged();
}

void PsFsm::onTick() {
    if (detached_ || !armed_ || !lyra::wire::GetPSInfo) return;
    ++tickNo_;
    if (pushedTuning_ != tuning()) pushTuning();
    int info[16] = {};
    lyra::wire::GetPSInfo(kTxa, info);

    const auto d = PsCalcThread::instance().takeFeedDiag();
    feedSpr_   = d.spr;
    ddc0Dbfs_  = peakToDbfs(d.peakDdc0, d.spr);
    ddc1Dbfs_  = peakToDbfs(d.peakDdc1, d.spr);

    // The engine writes info[4] only when a calibration pass succeeds,
    // so it can sit frozen after a drive or pad change. The live ratio
    // follows the coupler every tick; prefer it when it is valid.
    engineFb_ = info[4];
    // info[5] counts calibrations that fitted, info[7] every one started.
    // WDSP 2.11 raises info[5] even when its over-drive check then stops the
    // correction; 2.2.0 makes that check first, so with feedback too hot
    // info[5] never moves and the pad would never be raised.
    // info[0] set means that attempt stopped before it measured the
    // feedback, so info[4] is still the previous reading: do not use it.
    const bool v220 = lyra::wire::wdsp_engine_version() >= 220;
    const int tries = v220 ? info[7] : info[5];
    calAttempt_ = prevTries_ >= 0 && tries > prevTries_
                  && (!v220 || info[0] == 0);
    prevTries_ = tries;
    engineFlags_ = v220 ? info[6] : 0;
    if (mox_ && (engineFlags_ & 4) && !(engineFlags_ & 2)) {
        if (levelLowTicks_ < kLevelLowTicks) ++levelLowTicks_;
    } else {
        levelLowTicks_ = 0;
    }
    if (!mox_) {
        overdriveStop_.reset();
    } else if (v220 && calAttempt_
               && overdriveStop_.attempt(engineFb_, engineFlags_)) {
        qWarning("[PS] over-driven on %d calibrations in a row: switching "
                 "PureSignal off  fb=%d att=%d maxTx=%.3f",
                 OverdriveStop::kInARow, engineFb_, lastAttDb_, maxTx_);
        emit overdriveStop();
    }
    updateLiveFb(d.peakDdc0, d.peakDdc1, d.spr);
    if (lyra::wire::GetPSMaxTX)
        lyra::wire::GetPSMaxTX(kTxa, &maxTx_);
    tickOverdrive(info[6]);
    diagTick(info, d.peakDdc0, d.peakDdc1);
    const int fbNow = liveFbValid_ ? liveFb_ : info[4];

    if (wipeTicksLeft_ > 0) {
        --wipeTicksLeft_;
        if (liveFbValid_) feedbackLevel_ = liveFb_;
        emit telemetryChanged();
        tickAutoAtt(fbNow);
        return;
    }

    const int rawCal = info[5];
    if (waitingNewCal_ && rawCal > calBaseline_)
        waitingNewCal_ = false;

    feedbackLevel_ = fbNow;

    if (waitingNewCal_) {
        // Keep the panel/graph blank until WDSP starts a new collection.
        // FB is a live coupler reading — restore that one so the operator
        // can still see whether the sampler is present.
        std::memset(info_, 0, sizeof(info_));
        info_[4] = feedbackLevel_;
        calCount_ = 0;
        correcting_ = false;
        fsmState_ = info[15];
        emit telemetryChanged();
        tickAutoAtt(feedbackLevel_);
        return;
    }

    std::memcpy(info_, info, sizeof(info_));
    calCount_ = std::max(0, rawCal - calBaseline_);
    info_[5] = calCount_;
    correcting_ = info[14] != 0;
    info_[14] = correcting_ ? 1 : 0;
    fsmState_ = info[15];
    if (tickNo_ % 3 == 0)  // keep the plot at ~3 Hz
        pollAmpPlot();
    emit telemetryChanged();
    tickAutoAtt(feedbackLevel_);
}

// PS-WORKAROUND W3 (docs/architecture/ps_workarounds.md)
void PsFsm::tickOverdrive(int chk6) {
    // Bit 1 of info[6] is the PS 3.0 engine's over-drive stop (the
    // threshold set by the correction hold setting). The classic engine
    // uses that bit for something else, so it gets no warning.
    const bool flag = mox_ && !lyra::wire::ps_engine_classic() && (chk6 & 2);
    const bool was = overdriveTicks_ > 0;
    if (flag && !(lastChk6_ & 2))
        qWarning("[PS] over-drive: engine stopped correcting (amplifier "
                 "over-driven)  maxTx=%.3f hwPeak=%.3f att=%d",
                 maxTx_, hwPeak_, lastAttDb_);
    lastChk6_ = mox_ ? chk6 : 0;
    if (flag)
        overdriveTicks_ = kOverdriveHoldTicks;
    else if (overdriveTicks_ > 0)
        --overdriveTicks_;
    if (was != (overdriveTicks_ > 0))
        emit telemetryChanged();
}

// PS-WORKAROUND W4 (docs/architecture/ps_workarounds.md)
void PsFsm::updateLiveFb(float peakRx, float peakTx, int spr) {
    liveFbFresh_ = false;
    if (!mox_ || spr <= 0) {
        liveFbValid_ = false;
        liveFbHistN_ = 0;
        liveFbAgeTicks_ = 0;
        return;
    }
    // Ignore the first ~0.5 s after key-up: while the radio switches the
    // feedback routing, both DDCs briefly carry the antenna input (peaks
    // far above SetPk) and the ratio is meaningless.
    if (++moxTicks_ <= 5)
        return;
    // Only trust windows with real drive: near the top of the range the
    // ratio is what the engine calls FB (256 * RX / TX at the hw peak).
    // A TX peak well above SetPk cannot be the TX reference — reject it.
    const double gate = std::max(0.02, 0.3 * hwPeak_);
    const double ceil = 1.5 * hwPeak_;
    if (peakTx >= gate && peakTx <= ceil && peakRx > 1.0e-9f) {
        int v = static_cast<int>(std::lround(
            256.0 * static_cast<double>(peakRx) / static_cast<double>(peakTx)));
        v = std::clamp(v, 0, 999);
        liveFbHist_[2] = liveFbHist_[1];
        liveFbHist_[1] = liveFbHist_[0];
        liveFbHist_[0] = v;
        liveFbHistN_ = std::min(liveFbHistN_ + 1, 3);
        if (liveFbHistN_ == 3) {
            int a = liveFbHist_[0], b = liveFbHist_[1], c = liveFbHist_[2];
            liveFb_ = std::max(std::min(a, b), std::min(std::max(a, b), c));
        } else {
            liveFb_ = v;
        }
        liveFbValid_ = true;
        liveFbFresh_ = true;
        liveFbAgeTicks_ = 0;
    } else if (liveFbValid_ && ++liveFbAgeTicks_ > kTicksPerSec) {
        // No usable drive for ~1 s (voice pause): fall back to engine FB.
        liveFbValid_ = false;
        liveFbHistN_ = 0;
    }
}

void PsFsm::diagTick(const int *info, float peakRx, float peakTx) {
    if (!g_diagLog.load()) return;
    diagPeakRx_ = std::max(diagPeakRx_, peakRx);
    diagPeakTx_ = std::max(diagPeakTx_, peakTx);

    const int chk6 = info[6];
    // Bit 1 of info[6] is the 2.x engine's deadlock reset. The classic
    // engine uses info[6] for fit-check flags (bit 1 = empty segment),
    // so only count resets on the 2.x engine.
    if (!lyra::wire::ps_engine_classic() &&
        (chk6 & 2) && !(diagLastChk6_ & 2)) {
        ++diagEngineResets_;
        qWarning("[PS] ENGINE RESET (top-of-range check, sln.chk 0x%x)"
                 "  liveFb=%d engFb=%d att=%d maxTx=%.3f hwPeak=%.3f",
                 chk6, liveFbValid_ ? liveFb_ : -1, info[4], lastAttDb_,
                 maxTx_, hwPeak_);
    }
    diagLastChk6_ = chk6;

    if (++diagTicks_ < kTicksPerSec) return;
    diagTicks_ = 0;
    if (mox_) {
        qWarning("[PS] st=%d corr=%d cal=%d try=%d fit=%x/%x/%x/%x chk=0x%x"
                 " engFb=%d liveFb=%d att=%d rxPk=%.4f txPk=%.4f"
                 " maxTx=%.3f hwPeak=%.3f resets=%d dog=%d",
                 info[15], info[14], info[5], info[7],
                 info[0], info[1], info[2], info[3], chk6,
                 info[4], liveFbValid_ ? liveFb_ : -1, lastAttDb_,
                 diagPeakRx_, diagPeakTx_, maxTx_, hwPeak_,
                 diagEngineResets_, info[13]);
        // TX level before the PS stage (ALC meter, after the two-tone
        // generator) and after it (output meter), plus the IQ peak sent
        // to the radio. With a working correction on a compressing amp
        // the output peak should rise relative to the ALC peak.
        const double alcPk = lyra::wire::GetTXAMeter
            ? lyra::wire::GetTXAMeter(kTxa, 12) : -999.0;   // TXA_ALC_PK
        const double outPk = lyra::wire::GetTXAMeter
            ? lyra::wire::GetTXAMeter(kTxa, 15) : -999.0;   // TXA_OUT_PK
        qWarning("[PS] corrGain lo/mid/top=%.3f/%.3f/%.3f"
                 " corrPh lo/mid=%.1f/%.1f deg phsRef=%.1f deg%s"
                 " ampComp=%.2f dB  alcPk=%.2f outPk=%.2f dB ducPk=%.3f",
                 corrGainLow_, corrGainMid_, corrGainTop_,
                 corrPhLow_, corrPhMid_, corrPhsRef_,
                 corrValid_ ? "" : " (no curve yet)",
                 ampCompDb_, alcPk, outPk,
                 lyra::wire::p2TxCmasterLastPeak());
    }
    diagPeakRx_ = 0.f;
    diagPeakTx_ = 0.f;
}

bool PsFsm::writeAttPad(int next) {
    if (next < attMinDb_) next = attMinDb_;
    if (next > attMaxDb_) next = attMaxDb_;
    if (next == lastAttDb_) return false;
    if (g_diagLog.load())
        qWarning("[PS] auto-att %d -> %d dB  (FB used=%d, live=%d, engine=%d)",
                 lastAttDb_, next, feedbackLevel_,
                 liveFbValid_ ? liveFb_ : -1, engineFb_);
    lastAttDb_ = next;
    liveFbHistN_ = 0;  // next live sample reflects the new pad
    if (attnWriter_)
        attnWriter_(next);
    emit telemetryChanged();
    return true;
}

void PsFsm::tickAutoAtt(int fb) {
    // DeskHPSDR ps_menu.c two-tone timer: pad on the radio, then
    // tx_ps_reset on the next tick, then tx_ps_resume. Never
    // SetPSControl(reset) and automode in the same call — WDSP
    // samples reset then sees automode and LCOLLECT is aborted.
    if (clearPending_) return;
    switch (autoAttState_) {
    case kAttHoldForReset:
        if (lyra::wire::SetPSControl)
            lyra::wire::SetPSControl(kTxa, 1, 0, 0, 0);
        autoAttState_ = kAttHoldForResume;
        return;
    case kAttHoldForResume:
        resumeAfterReset();
        autoAttState_ = kAttMonitor;
        return;
    case kAttMonitor:
        break;
    }

    if (!mox_ || !attnWriter_) return;
    // PS-WORKAROUND W5 (docs/architecture/ps_workarounds.md)
    // First ~0.5 s after key-down: no live FB yet and the engine FB is
    // still 0 (no calibration since arm/reset). Judging that 0 as "too
    // low" dropped the pad all the way to 0 dB for a moment on the first
    // key-down. Wait for real readings.
    if (moxTicks_ <= 5)
        return;
    if (settleTicks_ > 0) {
        --settleTicks_;
        return;
    }

    // PS-WORKAROUND W4 (docs/architecture/ps_workarounds.md)
    // Two-tone only: a steady tone gives a steady live FB.
    if (twoTone_.load() && liveFbValid_) {
        // Live FB follows the coupler, so act on it directly; then
        // give the new pad ~0.5 s to show up before judging again.
        // Step only after two fresh readings in a row agree it is out
        // of the window — one odd window must not move the pad.
        if (!liveFbFresh_)
            return;
        if (!autoAttNeedsStep(fb, lastAttDb_, attMinDb_, attMaxDb_)) {
            liveOutCount_ = 0;
            return;
        }
        if (++liveOutCount_ < 2)
            return;
        liveOutCount_ = 0;
        if (!writeAttPad(lastAttDb_ + autoAttDeltaDb(fb)))
            return;
        autoAttState_ = kAttHoldForReset;
        settleTicks_ = 5;
        return;
    }

    // Voice (and two-tone without a live reading): judge the pad only
    // right after the engine finishes a calibration attempt, using the
    // engine's own FB, which it measures at the drive peak. Voice level
    // changes between syllables do not move the pad, so collection can
    // finish. Window 128..181.
    (void)fb;
    if (!calAttempt_)
        return;
    const int efb = engineFb_;
    if (!voicePadNeedsStep(efb, engineFlags_, lastAttDb_, attMinDb_,
                           lyra::wire::wdsp_engine_version() >= 220))
        return;
    const bool hl2 = attMinDb_ < 0;
    double ddB;
    if (efb <= 256) {
        ddB = 20.0 * std::log10(static_cast<double>(efb) / 152.293);
        if (std::isnan(ddB)) ddB = hl2 ? 10.0 : 31.1;
        if (ddB < -100.0) ddB = hl2 ? -10.0 : -100.0;
        if (ddB > 100.0) ddB = hl2 ? 10.0 : 100.0;
    } else {
        ddB = hl2 ? 10.0 : 31.1;
    }
    const int delta = static_cast<int>(std::lround(ddB));
    if (!writeAttPad(lastAttDb_ + delta))
        return;
    autoAttState_ = kAttHoldForReset;
}

void PsFsm::pollAmpPlot() {
    using namespace lyra::wire;
    if (!GetPSDisp || plotHeld_) return;

    constexpr int kInts = 16;
    constexpr int kSpi  = 256;
    constexpr int kN    = kInts * kSpi;
    constexpr int kCoef = 4 * kInts;
    constexpr int kCorr = 256;
    constexpr int kDispPts = 512;
    constexpr double kSmooth = 0.22;

    if (dispX_.size() != static_cast<size_t>(kN)) {
        dispX_.assign(kN, 0.0);
        dispYm_.assign(kN, 0.0);
        dispYc_.assign(kN, 0.0);
        dispYs_.assign(kN, 0.0);
        dispCm_.assign(kCoef, 0.0);
        dispCc_.assign(kCoef, 0.0);
        dispCs_.assign(kCoef, 0.0);
        dispXmCor_.assign(kDispPts, 0.0);
        dispYmCor_.assign(kDispPts, 0.0);
        dispXaCor_.assign(kDispPts, 0.0);
        dispYaCor_.assign(kDispPts, 0.0);
    }

    int nsamps = 0;
    int cpts = 0;
    double phsRef = 0.0;
    get_ps_disp(kTxa,
                dispX_.data(), dispYm_.data(), dispYc_.data(), dispYs_.data(),
                dispCm_.data(), dispCc_.data(), dispCs_.data(),
                dispXmCor_.data(), dispYmCor_.data(),
                dispXaCor_.data(), dispYaCor_.data(),
                &nsamps, &cpts, &phsRef);
    corrPhsRef_ = phsRef;
    if (ps_engine_classic()) {
        // Classic engine: cm/cc/cs are cubic segments over 16 equal
        // intervals of the normalised drive (0..1). Evaluate gain and
        // phase at 25 / 50 / 100 % for the diagnostic log.
        auto seg = [&](const std::vector<double> &c, double x) {
            int k = static_cast<int>(x * kInts);
            if (k > kInts - 1) k = kInts - 1;
            if (k < 0) k = 0;
            const double dx = x - static_cast<double>(k) / kInts;
            const size_t b = static_cast<size_t>(4 * k);
            return c[b] + dx * (c[b + 1] + dx * (c[b + 2] + dx * c[b + 3]));
        };
        auto phDeg = [&](double x) {
            return std::atan2(seg(dispCs_, x), seg(dispCc_, x)) * 57.29577951308232;
        };
        const double gTop = seg(dispCm_, 1.0);
        if (gTop > 0.0) {
            corrGainLow_ = seg(dispCm_, 0.25);
            corrGainMid_ = seg(dispCm_, 0.5);
            corrGainTop_ = gTop;
            corrPhLow_   = phDeg(0.25);
            corrPhMid_   = phDeg(0.5);
            corrPhTop_   = phDeg(1.0);
            corrValid_   = true;
        }
    }
    // Diagnostic summary: correction gain/phase the engine applies at
    // 25 % / 50 % / 100 % of the drive range (1.0 / 0 deg = none), and the
    // measured amplifier compression (top vs mid of the scatter).
    if (cpts > 2) {
        const int n = std::min(cpts, kDispPts);
        const int iLow = (n - 1) / 4, iMid = (n - 1) / 2, iTop = n - 1;
        corrGainLow_ = dispYmCor_[static_cast<size_t>(iLow)];
        corrGainMid_ = dispYmCor_[static_cast<size_t>(iMid)];
        corrGainTop_ = dispYmCor_[static_cast<size_t>(iTop)];
        corrPhLow_   = dispYaCor_[static_cast<size_t>(iLow)];
        corrPhMid_   = dispYaCor_[static_cast<size_t>(iMid)];
        corrPhTop_   = dispYaCor_[static_cast<size_t>(iTop)];
        corrValid_   = true;
    }
    {
        double sTop = 0.0, sMid = 0.0;
        int nTop = 0, nMid = 0;
        const int lim = (nsamps > 0) ? std::min(nsamps, kN) : 0;
        for (int i = 0; i < lim; ++i) {
            const double xin = dispX_[static_cast<size_t>(i)];
            const double g   = dispYm_[static_cast<size_t>(i)];
            if (g <= 0.0) continue;
            if (xin >= 0.9) { sTop += g; ++nTop; }
            else if (xin >= 0.4 && xin <= 0.6) { sMid += g; ++nMid; }
        }
        if (nTop > 0 && nMid > 0 && sMid > 0.0) {
            ampCompDb_ = 20.0 * std::log10((sTop / nTop) / (sMid / nMid));
            ampCompValid_ = true;
        }
    }
    // Amp View shows a curve only while the engine really uses it; the last
    // one stays readable after you unkey.
    if (correcting_ && corrValid_)
        corrShown_ = psCorrNumbers(corrGainLow_, corrGainMid_, corrGainTop_,
                                   corrPhLow_, corrPhMid_, corrPhTop_);

    int scatterN = kN;
    if (nsamps > 0)
        scatterN = std::min(nsamps, kN);

    constexpr int kBins = 96;
    std::vector<double> binSum(kBins, 0.0);
    std::vector<int>    binN(kBins, 0);
    for (int i = 0; i < scatterN; ++i) {
        const double xin = dispX_[static_cast<size_t>(i)];
        const double g   = dispYm_[static_cast<size_t>(i)];
        if (xin <= 0.0 || g <= 0.0) continue;
        int b = static_cast<int>(xin * kBins);
        if (b < 0) b = 0;
        if (b >= kBins) b = kBins - 1;
        binSum[static_cast<size_t>(b)] += g * xin;
        binN[static_cast<size_t>(b)] += 1;
    }
    if (magEwma_.size() != static_cast<size_t>(kBins))
        magEwma_.assign(kBins, 0.0);
    ampMagX_.clear();
    ampMagY_.clear();
    ampMagX_.reserve(kBins);
    ampMagY_.reserve(kBins);
    for (int b = 0; b < kBins; ++b) {
        const size_t bi = static_cast<size_t>(b);
        if (binN[bi] > 0) {
            const double y = binSum[bi] / static_cast<double>(binN[bi]);
            magEwma_[bi] = (magEwma_[bi] <= 0.0)
                ? y
                : kSmooth * y + (1.0 - kSmooth) * magEwma_[bi];
        }
        if (magEwma_[bi] <= 0.0) continue;
        ampMagX_.append((static_cast<double>(b) + 0.5)
                        / static_cast<double>(kBins));
        ampMagY_.append(magEwma_[bi]);
    }

    ampCorrX_.clear();
    ampCorrY_.clear();
    if (cpts > 0) {
        const int n = std::min(cpts, kDispPts);
        if (corrEwma_.size() != static_cast<size_t>(n))
            corrEwma_.assign(static_cast<size_t>(n), 0.0);
        ampCorrX_.reserve(n);
        ampCorrY_.reserve(n);
        for (int i = 0; i < n; ++i) {
            const size_t ii = static_cast<size_t>(i);
            const double qx = dispXmCor_[ii];
            const double y  = psCorrectedLevel(qx, dispYmCor_[ii]);
            corrEwma_[ii] = (corrEwma_[ii] <= 0.0)
                ? y
                : kSmooth * y + (1.0 - kSmooth) * corrEwma_[ii];
            ampCorrX_.append(qx);
            ampCorrY_.append(corrEwma_[ii]);
        }
        return;
    }

    if (corrEwma_.size() != static_cast<size_t>(kCorr))
        corrEwma_.assign(kCorr, 0.0);
    ampCorrX_.reserve(kCorr);
    ampCorrY_.reserve(kCorr);
    for (int i = 0; i < kCorr; ++i) {
        const double qx = (kCorr > 1)
            ? static_cast<double>(i) / static_cast<double>(kCorr - 1)
            : 0.0;
        int k = static_cast<int>(qx * kInts);
        if (k > kInts - 1) k = kInts - 1;
        const double dx = qx - static_cast<double>(k) / static_cast<double>(kInts);
        const double *c = dispCm_.data() + 4 * k;
        const double qym = c[0] + dx * (c[1] + dx * (c[2] + dx * c[3]));
        const double y = psCorrectedLevel(qx, qym);
        const size_t ii = static_cast<size_t>(i);
        corrEwma_[ii] = (corrEwma_[ii] <= 0.0)
            ? y
            : kSmooth * y + (1.0 - kSmooth) * corrEwma_[ii];
        ampCorrX_.append(qx);
        ampCorrY_.append(corrEwma_[ii]);
    }
}

}  // namespace lyra::ps
