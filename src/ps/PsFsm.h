// PureSignal host FSM: SetPS* + GetPSInfo poll + auto-att.
// Host never calls SetTXAiqc* (deskHPSDR never does).

#pragma once

#include "PsCorrNumbers.h"
#include "ps/PsAutoAtt.h"
#include "ps/PsTuning.h"

#include <QObject>
#include <QTimer>
#include <QVariantList>
#include <atomic>
#include <functional>
#include <vector>

namespace lyra::ps {

class PsFsm : public QObject {
    Q_OBJECT
public:
    explicit PsFsm(QObject *parent = nullptr);

    void setAttnWriter(std::function<void(int)> fn);
    // HL2 TX step-att: min -28 max 31, MOX seed 31 (ATT-on-TX floor).
    // Brick/Hermes P2 ADC0: min 0 max 31, MOX seed 0 (coupler not muted).
    void setAttnRange(int minDb, int maxDb, int moxSeed);
    // Reload a saved pad without reseeding the range (per-band ps_tx_att).
    void restoreLastAtt(int db);
    void writeLastAtt();
    int  moxSeedAttDb() const { return moxSeedAttDb_; }
    void setFeedbackRateHz(int hz);

    void setArmed(bool on);
    void setMox(bool on);
    // Two-tone test running. The auto-attenuator follows the live FB only
    // during a two-tone; in voice it waits for a calibration attempt.
    void setTwoToneActive(bool on) { twoTone_.store(on); }
    void reset();
    // TX moved to another band: the learned correction no longer fits.
    void clearForBandChange();
    // App exit, before the TX channel is freed: stop all engine calls.
    void detachEngine();
    void setHwPeak(double peak);
    void captureGetPk();
    void setPlotHeld(bool on);
    bool plotHeld() const { return plotHeld_; }

    int  autoAttDb() const { return lastAttDb_; }
    // Shown FB: live coupler/TX ratio when valid, else engine info[4].
    int  feedbackLevel() const { return feedbackLevel_; }
    int  engineFeedbackLevel() const { return engineFb_; }
    int  liveFeedbackLevel() const { return liveFbValid_ ? liveFb_ : -1; }

    // Optional "[PS]" diagnostic lines into lyra-log.txt (ps/diagLog).
    static void setDiagLogEnabled(bool on);
    static bool diagLogEnabled();

    // Correction hold: the engine's top-of-range check
    // (SetPSDeadlockMinFrac). 0.06 normal (stock WDSP), 0.04 lenient
    // (default), 0.02 most lenient. Saved in ps/holdThreshold; takes effect
    // when PS is armed and on every key-down.
    static void setHoldThreshold(double frac);
    static double holdThreshold();

    // Timing settings, saved in ps/moxWait, ps/calWait, ps/ampDelayNs. While
    // PureSignal is on, a change reaches the engine within about 0.1 s.
    static void setTuning(PsTuning t);
    static PsTuning tuning();
    // Delay the engine really uses, in ns (it works in 20 ns steps); NaN
    // until it has been set once.
    static double appliedDelayNs();

    // Over-drive warning: the PS 3.0 engine flags info[6] bit 1 when it
    // gives up because the corrected signal can no longer reach the top
    // of the drive range. Shown for a few seconds after each flag.
    // Saved in ps/overdriveWarning (default on).
    static void setOverdriveWarningEnabled(bool on);
    static bool overdriveWarningEnabled();
    bool overdriven() const;
    // PS 3.0 engine: calibration cannot finish because the audio never quite
    // reaches the top of the drive range (info[6] bit 2), for about 2 s.
    bool levelLow() const { return levelLowTicks_ >= kLevelLowTicks; }
    int  fsmState() const { return fsmState_; }
    bool correcting() const { return correcting_; }
    int  calCount() const { return calCount_; }
    int  ddc0Dbfs() const { return ddc0Dbfs_; }
    int  ddc1Dbfs() const { return ddc1Dbfs_; }
    int  feedSpr() const { return feedSpr_; }
    double hwPeak() const { return hwPeak_; }
    double maxTx() const { return maxTx_; }
    double getPkHold() const { return getPkHold_; }
    const QVariantList &ampMagX() const { return ampMagX_; }
    const QVariantList &ampMagY() const { return ampMagY_; }
    const QVariantList &ampCorrX() const { return ampCorrX_; }
    const QVariantList &ampCorrY() const { return ampCorrY_; }
    // Correction in numbers, from the last curve: gain in dB and phase in
    // degrees at 25 % and 50 % drive against full drive, then the amplifier's
    // compression in dB (NaN = not measured). Empty until there is a curve.
    QVariantList corrNumbers() const;
    QVariantList info() const;

signals:
    void telemetryChanged();
    // Over-driven on several calibrations in a row: switch PureSignal off.
    void overdriveStop();

private:
    void onTick();
    void pushArm();
    void pushTuning();
    void pushDisarm();
    void pollAmpPlot();
    void resumeAfterReset();
    void doReset(const char *why);
    void beginClear();
    void clearStep();
    void wipeOperatorUi();
    void tickAutoAtt(int fb);
    bool writeAttPad(int next);
    void tickOverdrive(int chk6);
    void updateLiveFb(float peakRx, float peakTx, int spr);
    void diagTick(const int *info, float peakRx, float peakTx);

    enum AutoAttState : int {
        kAttMonitor = 0,
        kAttHoldForReset = 1,
        kAttHoldForResume = 2,
    };

    QTimer timer_;
    QTimer clearTimer_;
    bool clearPending_ = false;  // reset asked for, engine not done yet
    bool detached_ = false;
    std::function<void(int)> attnWriter_;
    int  attMinDb_ = -28;
    int  attMaxDb_ = 31;
    int  moxSeedAttDb_ = 31;
    int  feedbackRateHz_ = 192000;
    bool armed_ = false;
    bool mox_ = false;
    int  feedbackLevel_ = 0;
    int  engineFb_ = 0;
    // Live FB = 256 * peak|DDC0| / peak|DDC1| over the poll window
    // (engine FB is 256 * RX/TX at the hw peak; same ratio, but the
    // engine only writes it after a successful calibration pass).
    int  liveFb_ = 0;
    bool liveFbValid_ = false;
    int  liveFbAgeTicks_ = 0;
    int  liveFbHist_[3] = {0, 0, 0};
    int  liveFbHistN_ = 0;
    int  settleTicks_ = 0;
    int  moxTicks_ = 0;          // ticks since MOX on (key-up junk guard)
    bool liveFbFresh_ = false;   // a new live sample arrived this tick
    int  liveOutCount_ = 0;      // consecutive fresh out-of-window readings
    // Correction summary from GetPSDisp (log and Amp View).
    bool   corrValid_ = false;
    double corrGainLow_ = 0.0, corrGainMid_ = 0.0, corrGainTop_ = 0.0;
    double corrPhLow_ = 0.0, corrPhMid_ = 0.0, corrPhsRef_ = 0.0;
    double corrPhTop_ = 0.0;
    double ampCompDb_ = 0.0;
    bool   ampCompValid_ = false;
    PsCorrNumbers corrShown_;        // what Amp View shows
    void forgetCorrNumbers();
    int  tickNo_ = 0;
    PsTuning pushedTuning_;
    // Diagnostic-log state.
    int  diagTicks_ = 0;
    int  diagEngineResets_ = 0;
    int  diagLastChk6_ = 0;
    int  lastChk6_ = 0;
    int  overdriveTicks_ = 0;        // >0 while the warning is showing
    int  diagLastState_ = -1;
    float diagPeakRx_ = 0.f;
    float diagPeakTx_ = 0.f;
    int  fsmState_ = 0;
    int  calCount_ = 0;
    bool correcting_ = false;
    int  lastAttDb_ = 0;
    int  lastSeenFb_ = -1;
    int  staleFbTicks_ = 0;
    int  autoAttState_ = kAttMonitor;
    int  calBaseline_ = 0;
    int  wipeTicksLeft_ = 0;
    bool waitingNewCal_ = false;
    int  info_[16] = {};
    std::atomic<bool> twoTone_{false};
    static constexpr int kLevelLowTicks = 20;
    int  levelLowTicks_ = 0;
    int  engineFlags_ = 0;       // info[6] of this tick
    OverdriveStop overdriveStop_;
    int  prevTries_ = -1;        // engine calibration-attempt counter
    bool calAttempt_ = false;    // counter advanced this tick
    int  ddc0Dbfs_ = -999;
    int  ddc1Dbfs_ = -999;
    int  feedSpr_ = 0;
    double hwPeak_ = 0.233;
    double maxTx_ = 0.0;
    double getPkHold_ = 0.0;
    bool plotHeld_ = false;
    std::vector<double> magEwma_;
    std::vector<double> corrEwma_;
    std::vector<double> dispX_;
    std::vector<double> dispYm_;
    std::vector<double> dispYc_;
    std::vector<double> dispYs_;
    std::vector<double> dispCm_;
    std::vector<double> dispCc_;
    std::vector<double> dispCs_;
    std::vector<double> dispXmCor_;
    std::vector<double> dispYmCor_;
    std::vector<double> dispXaCor_;
    std::vector<double> dispYaCor_;
    QVariantList ampMagX_;
    QVariantList ampMagY_;
    QVariantList ampCorrX_;
    QVariantList ampCorrY_;
};

}  // namespace lyra::ps
