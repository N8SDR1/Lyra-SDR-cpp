// Lyra — Protocol 2 RX bridge implementation.  See P2RxBridge.h.

#include "P2RxBridge.h"

#include "FrameComposer.h"
#include "P2TuneHz.h"
#include "P2Session.h"
#include "P2TxCmaster.h"
#include "Router.h"
#include "bandmemory.h"
#include "bands.h"
#include "xvtrslots.h"
#include "hardware/HardwareCatalog.h"
#include "hl2_stream.h"
#include "rig/RadioCapabilities.h"
#include "rig/RigRegistry.h"
#include "rig/RigScope.h"
#include "wdsp_engine.h"

#include <utility>
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QMetaObject>
#include <QSettings>
#include <QTimer>
#include <QVariantMap>
#include <QtDebug>
#include <algorithm>
#include <cmath>
#include <vector>

namespace lyra::wire {

namespace {
// Legal Protocol 2 DDC rates (kHz) — p2app rejects the whole DDC
// config packet on any other value (protocol2_command.c).
bool p2RateLegal(int khz) {
    return khz == 48 || khz == 96 || khz == 192 ||
           khz == 384 || khz == 768 || khz == 1536;
}

QString rigScopedKey(const QString &rigId, const QString &logicalKey) {
    if (!rigId.isEmpty())
        return QStringLiteral("rig/%1/%2").arg(rigId, logicalKey);
    return lyra::rig::scope::rigKey(logicalKey);
}

QString frontEndBandPrefix(const QString &rigId, const QString &band) {
    if (band.isEmpty()) return QString();
    return rigScopedKey(rigId, QStringLiteral("band_mem/")) +
           band + QStringLiteral("/p2/");
}
} // namespace

P2RxBridge::P2RxBridge(lyra::ipc::HL2Stream *stream,
                       lyra::dsp::WdspEngine *engine, QObject *parent)
    : QObject(parent), stream_(stream), engine_(engine),
      divExt_(std::make_unique<lyra::dsp::DivExt>()),
      autoNull_(std::make_unique<lyra::dsp::AutoNull>()) {
    // The operator picked an output on the Audio panel: remember it for
    // this radio.
    if (engine_)
        connect(engine_, &lyra::dsp::WdspEngine::radioOutputPicked, this,
                [this](bool radio) {
                    if (rigId_.isEmpty()) return;
                    auto p = lyra::rig::registry::rig(rigId_);
                    if (!p.isValid()) return;
                    p.audioRoute = radio ? QStringLiteral("radio")
                                         : QStringLiteral("pc");
                    lyra::rig::registry::upsertRig(p);
                });
    session_ = new P2Session();          // parentless — moves to thread_
    session_->moveToThread(&thread_);
    connect(&thread_, &QThread::finished, session_, &QObject::deleteLater);
    thread_.setObjectName(QStringLiteral("lyra-p2-session"));
    thread_.start();

    // IQ frames → interleaved normalized doubles → router 0.  The
    // context object is session_, so this runs ON the session thread
    // (direct call at emit time) — the single feeder thread.  Decode
    // recipe = Thetis network.c:591-601: each 6-byte sample is I then
    // Q, big-endian signed 24-bit placed in the top 3 bytes of an
    // int32, scaled by 1/2^31.
    connect(session_, &P2Session::iqFrameReceived, session_,
            [sess = session_, div = divExt_.get(),
             gain = &divGainDb_, phase = &divPhaseDeg_,
             eng = engine_](int ddc, quint32 /*seq*/, const QByteArray &iq) {
                // One-ADC: DDC0 → RX1, DDC1 → RX2. Two-ADC class: DDC2 →
                // RX1, DDC3 → RX2, unless diversity is live — then DDC0
                // is the interleaved pair and RX1 is the mix. Live PS
                // still consumes DDC0 only and wins over diversity.
                if (ddc < 0 || ddc > 3)
                    return;
                static thread_local std::vector<double> buf;
                const int n = iq.size() / 6;
                buf.resize(static_cast<std::size_t>(n) * 2);
                const auto *u =
                    reinterpret_cast<const unsigned char *>(iq.constData());
                // Per frame, not per sample: 1.0 while PS is live (192 kHz
                // pair stream), else the 48 kHz one-ADC trim.
                const double scale = sess->iqSampleScale();
                for (int i = 0, k = 0; i < n; ++i, k += 6) {
                    const auto iRaw = static_cast<qint32>(
                        (u[k]     << 24) | (u[k + 1] << 16) | (u[k + 2] << 8));
                    const auto qRaw = static_cast<qint32>(
                        (u[k + 3] << 24) | (u[k + 4] << 16) | (u[k + 5] << 8));
                    buf[2 * static_cast<std::size_t>(i)]     =
                        iRaw / 2147483648.0 * scale;
                    buf[2 * static_cast<std::size_t>(i) + 1] =
                        qRaw / 2147483648.0 * scale;
                }
                if (sess->isPureSignalLive()) {
                    if (div && div->running())
                        div->setRunning(false);
                    if (ddc == 0)
                        sess->ingestPsccInterleaved(buf.data(), n);
                    return;
                }
                if (sess->diversityOverlayLive() && ddc == 0) {
                    const int pairs = n / 2;
                    if (pairs <= 0)
                        return;
                    static thread_local std::vector<double> s0, s1, mixed;
                    s0.resize(static_cast<std::size_t>(pairs) * 2);
                    s1.resize(static_cast<std::size_t>(pairs) * 2);
                    mixed.resize(static_cast<std::size_t>(pairs) * 2);
                    for (int i = 0; i < pairs; ++i) {
                        s0[static_cast<std::size_t>(2 * i)]     = buf[4 * i];
                        s0[static_cast<std::size_t>(2 * i) + 1] = buf[4 * i + 1];
                        s1[static_cast<std::size_t>(2 * i)]     = buf[4 * i + 2];
                        s1[static_cast<std::size_t>(2 * i) + 1] = buf[4 * i + 3];
                    }
                    if (div) {
                        div->setMix(gain->load(std::memory_order_relaxed),
                                    phase->load(std::memory_order_relaxed));
                    }
                    const bool mixedOk =
                        div && div->ensure(eng ? eng->wdspNative() : nullptr) &&
                        (div->setRunning(true), div->process(
                            pairs, s0.data(), s1.data(), mixed.data()));
                    if (!mixedOk) {
                        static bool logged = false;
                        if (!logged) {
                            logged = true;
                            qWarning("P2: diversity combiner unavailable — "
                                     "RX1 is ADC0 only");
                        }
                    }
                    xrouter(router_instance(0), 0, 0, pairs,
                            mixedOk ? mixed.data() : s0.data());
                    return;
                }
                if (div && div->running())
                    div->setRunning(false);
                sess->ingestPsccIq(ddc, buf.data(), n);
                if (ddc == sess->rx1DdcIndex())
                    xrouter(router_instance(0), 0, 0, n, buf.data());
                else if (sess->shouldFeedRx2(ddc))
                    xrouter(router_instance(0), 0, 2, n, buf.data());
            });

    // Session diagnostics → re-emit as our own logLine.  Does NOT
    // call qInfo() itself — MainWindow connects P2RxBridge::logLine
    // to qInfo() once, covering both these relayed session lines and
    // the bridge's own (hardware profile, audio route, ...); doing it
    // here too double-printed every session-originated line once that
    // connection existed (bench-caught 2026-07-20).
    connect(session_, &P2Session::logLine, this,
            [this](const QString &l) { emit logLine(l); });

    // Telemetry: HP status → real units via the active profile's
    // constants (Thetis convertToVolts/convertToAmps, console.cs:
    // volts = raw/4095·5·(23/1.1) from AIN3; amps = max(0,
    // (raw·5000/4095 − voff)/sens) from AIN4).  Light smoothing —
    // status arrives ~5/s in RX; the meter model smooths further.
    connect(session_, &P2Session::statusReceived, this,
            [this](quint32, quint8 pttBits, quint8 overflows,
                   quint16, quint16 fwdRaw, quint16 revRaw, quint16,
                   quint16 adc1Peak, quint16 adc2Peak,
                   quint16 ain3Raw, quint16 ain4Raw, quint16,
                   quint8, quint16 ducFifo) {
                ++radioPackets_;
                if (!running_) return;
                adcOverloadMask_ = overflows;
                adc1Peak_ = adc1Peak;
                adc2Peak_ = adc2Peak;
                ducFifoSamples_ = ducFifo;
                // HP u[5] bit0=ADC1, bit1=ADC2, bit2=ADC3.  An unused
                // ADC (open/floating) can sit in overflow while the
                // listening ADC is quiet — Auto Step must not walk the
                // pad on that.  Latch only the selected DDC's ADC.
                const int adc = rx1Converter();
                const quint8 selectedBit =
                    static_cast<quint8>(1u << adc);
                if ((overflows & selectedBit) != 0) {
                    adcOverflowSeen_ = true;
                    adcOverloadTier_ = 2;
                    overloadDecayPackets_ = 5;
                } else if (adcOverloadTier_ == 2) {
                    adcOverloadTier_ = 1;
                } else if (adcOverloadTier_ == 1 &&
                           --overloadDecayPackets_ <= 0) {
                    adcOverloadTier_ = 0;
                }
                if (hasVoltsAmps_) {
                    const double volts =
                        (ain3Raw / 4095.0) * 5.0 * ((22.0 + 1.0) / 1.1);
                    const double mv = ain4Raw * 5000.0 / 4095.0;
                    const double amps =
                        std::max(0.0, (mv - ampVoff_) / ampSens_);
                    supplyV_ = std::isnan(supplyV_)
                                   ? volts : supplyV_ + 0.5 * (volts - supplyV_);
                    paA_ = std::isnan(paA_)
                               ? amps : paA_ + 0.5 * (amps - paA_);
                }
                if (hasPowerTelemetry_) {
                    // fwd/rev counts -> watts with the session's coupler
                    // constants (hardware/PowerCoupler.h).
                    const bool sixMetres =
                        stream_ && stream_->txFreqHz() >= 50'000'000u;
                    const double fwd = coupler_.forwardW(fwdRaw);
                    const double rev = coupler_.reverseW(revRaw, sixMetres);
                    fwdPowerW_ = std::isnan(fwdPowerW_)
                        ? fwd : fwdPowerW_ + 0.35 * (fwd - fwdPowerW_);
                    revPowerW_ = std::isnan(revPowerW_)
                        ? rev : revPowerW_ + 0.35 * (rev - revPowerW_);
                    if (txTransmitting_ && !std::isnan(fwdPowerW_))
                        txPeakFwdW_ = std::max(txPeakFwdW_, fwdPowerW_);
                    // Feed the P2 coupler watts into HL2Stream's power model
                    // so the PA-Gain tab's Calibrate / Full-Output / watts-cap
                    // (which read stream_->fwdPowerW()) work on the Brick.
                    // P1/HL2 never reaches here — its prn path is unchanged.
                    if (stream_)
                        stream_->setPowerTelemetry(fwdPowerW_, revPowerW_);
                }

                // Saturn status byte 4 bit 0 is physical PTT OR keyer
                // activity (GetP2PTTKeyInputs). Feed edges into Lyra's
                // existing source-aware MOX FSM, behind its opt-in.  In CW,
                // with the radio's keyer on, the paddle path decides.
                if (stream_) stream_->onP2KeyLines(pttBits & 0x07);
                const bool hwPtt = (pttBits & 0x01u) != 0;
                const auto act = pttLine_.tick(hwPtt);
                if (act != lyra::tx::PttLine::Act::None && stream_
                        && stream_->hwPttEnabled()) {
                    if (act == lyra::tx::PttLine::Act::HeldAtConnect)
                        stream_->logPttHeldAtConnect();
                    else if (!(hwPtt && stream_->p2CwKeyer().on))
                        stream_->requestMoxFromHwPtt(hwPtt);
                }
                emit telemetryChanged();
            });

    connect(session_, &P2Session::txStateChanged, this,
            [this](bool ready, bool armed, bool transmitting,
                   bool paEnabled, int drive, bool fault,
                   const QString &detail) {
                const bool wasTransmitting = txTransmitting_;
                const bool wasPa = txPaEnabled_;
                const int wasDrive = txEffectiveDrive_;
                const double peakFwd = txPeakFwdW_;
                const qint64 keyedMs =
                    txOnAge_.isValid() ? txOnAge_.elapsed() : 0;
                txTransportReady_ = ready;
                txBenchArmed_ = armed;
                if (!armed)
                    txPaSettled_ = false;
                txTransmitting_ = transmitting;
                txPaEnabled_ = paEnabled;
                txEffectiveDrive_ = drive;
                txFaultLatched_ = fault;
                txStateDetail_ = detail;
                if (!wasTransmitting && transmitting) {
                    txPeakFwdW_ = 0.0;
                    txOnAge_.start();
                } else if (!transmitting) {
                    txOnAge_.invalidate();
                }
                if (fault && stream_ && stream_->moxActive())
                    stream_->requestMox(false);
                // PA was not already in receive, so this key must not stay
                // latched in the FSM. Not every key — only this refuse.
                // Tune clears itself on the MOX-off edge.
                if (detail.startsWith(QLatin1String(
                        "key refused, PA enable"))
                    && stream_ && stream_->moxActive())
                    stream_->requestMox(false);
                // A fault or a refused key forces the radio PA latch off. The
                // unkey that follows must rewrite PA enable and let it sit
                // in receive before the next key. A clean unkey does not
                // take this path — hooking it to every key was reverted.
                // A held key that asked for PA and a real drive byte and
                // never showed forward power is the same latch (desk Tune
                // closed the relay, host Tune stayed dark). Rewrite PA on
                // that unkey only.
                const bool keyRefused = detail.startsWith(
                    QLatin1String("key refused"));
                const bool returnedToRx = wasTransmitting && !transmitting;
                const bool darkKey = returnedToRx && wasPa && wasDrive >= 128
                    && peakFwd < 0.05 && keyedMs >= 400;
                if (fault || keyRefused || darkKey ||
                    (armed && returnedToRx && paNeedsResettle_)) {
                    paNeedsResettle_ = true;
                    if (armed)
                        txPaSettled_ = false;
                }
                emit txStateChanged();
                maybeAutoArmTx();
                if (paNeedsResettle_ && !fault && ready && armed &&
                    !transmitting) {
                    txPaSettled_ = false;
                    ensurePaSettled();
                } else if (!fault && ready && armed && !transmitting &&
                           !txPaSettled_) {
                    ensurePaSettled();
                }
            });

    // Connection confirmation: isRunning() must not go true until the
    // radio has actually answered.  open() only BINDS the socket and
    // fires off the general/HP packets — a stale DHCP address or an
    // offline radio would otherwise report "connected" forever (the
    // socket bind succeeds regardless of whether anything is
    // listening at the far end).  P2Session::started() fires from
    // parseStatus() the first time a real HP status packet comes
    // back, which is the earliest honest "the radio is there" signal
    // — mirrors how the P1 path only shows Connected after HL2Stream
    // itself confirms traffic, not merely after calling open().
    connect(session_, &P2Session::started, this, [this](const QString &ip) {
        if (!open_) return;   // a stale signal from a session we already left
        running_ = true;
        ip_      = ip;
        emit runningChanged();
        // HP status can arrive before running_ was true, so the Ready
        // auto-arm tick missed. Retry here so the first PTT is not
        // dropped until a later TX-state change.
        maybeAutoArmTx();
    });
    connect(session_, &P2Session::stopped, this, [this]() {
        if (!running_) return;
        running_ = false;
        emit runningChanged();
    });

    // VFO / RIT / CTUN follow: HL2Stream stays the tuning authority
    // (see header).  DDC0 matches P1 pushEffectiveRxFreq: locked at
    // ctuneCenterHz when CTUN is on, else dial+RIT.  DUC stays on
    // the heard/LED TX path (not the frozen pan).
    if (stream_) {
        // OC -> Brick3 byte [1401].  The bits are whatever HL2Stream's
        // OcControl resolved (ham row, SWL broadcast row, Xvtr chip, or 0)
        // and are only non-zero when the OC accessory is enabled for THIS
        // rig bucket — reloadOcFromDisk() defaults non-HL2 families to Off,
        // so SWL rows never reach a P2 radio unless the operator opts in.
        connect(stream_, &lyra::ipc::HL2Stream::ocBitsChanged, this,
                [this](int bits) {
                    if (!session_) return;
                    QMetaObject::invokeMethod(session_, [s = session_, bits]() {
                        s->setOcOutput(static_cast<quint8>(bits & 0x7F));
                    });
                });
        connect(stream_, &lyra::ipc::HL2Stream::rx1FreqChanged, this,
                [this]() { pushDialToSession(); });
        connect(stream_, &lyra::ipc::HL2Stream::ritChanged, this,
                [this]() { pushDialToSession(); });
        connect(stream_, &lyra::ipc::HL2Stream::ctuneChanged, this,
                [this]() { pushDialToSession(); });
        connect(stream_, &lyra::ipc::HL2Stream::subEnabledChanged, this,
                [this]() { syncRx2Ddc(); });
        divGainDb_.store(stream_->diversityGainDb(), std::memory_order_relaxed);
        divPhaseDeg_.store(stream_->diversityPhaseDeg(),
                           std::memory_order_relaxed);
        connect(stream_, &lyra::ipc::HL2Stream::diversityArmedChanged, this,
                [this](bool on) {
                    if (!open_ || !session_) return;
                    auto *s = session_;
                    QMetaObject::invokeMethod(s, [s, on]() {
                        s->setDiversityArmed(on);
                    });
                });
        connect(stream_, &lyra::ipc::HL2Stream::diversityGainDbChanged, this,
                [this]() {
                    if (stream_)
                        divGainDb_.store(stream_->diversityGainDb(),
                                         std::memory_order_relaxed);
                });
        connect(stream_, &lyra::ipc::HL2Stream::diversityPhaseDegChanged, this,
                [this]() {
                    if (stream_)
                        divPhaseDeg_.store(stream_->diversityPhaseDeg(),
                                           std::memory_order_relaxed);
                });
        // Auto diversity follows the filter, CTUN offset, mode and rate by
        // looking five times a second; the buttons act at once.
        divAutoTimer_.setInterval(200);
        connect(&divAutoTimer_, &QTimer::timeout, this,
                [this]() { syncAutoNull(); });
        connect(stream_, &lyra::ipc::HL2Stream::diversityAutoChanged, this,
                [this]() { syncAutoNull(); });
        connect(stream_, &lyra::ipc::HL2Stream::diversityArmedChanged, this,
                [this](bool) { syncAutoNull(); });
        connect(stream_, &lyra::ipc::HL2Stream::diversityAcquireRequested,
                this, [this]() { syncAutoNull(); autoNull_->acquire(); });
        connect(stream_, &lyra::ipc::HL2Stream::diversityBandChanged, this,
                [this]() { syncAutoNull(); autoNull_->restart(); });
        if (QCoreApplication::instance())   // its thread lives in the DSP library: end it first
            connect(QCoreApplication::instance(), &QCoreApplication::aboutToQuit, this, [this]() {
                divAutoTimer_.stop();
                autoNull_->shutdown();
            });
        connect(stream_, &lyra::ipc::HL2Stream::rx2FreqChanged, this,
                [this]() { syncRx2Ddc(); });
        connect(stream_, &lyra::ipc::HL2Stream::splitEnabledChanged, this,
                [this]() { pushDialToSession(); });
        connect(stream_, &lyra::ipc::HL2Stream::vfoBHzChanged, this,
                [this]() { pushDialToSession(); });
        connect(stream_, &lyra::ipc::HL2Stream::xitChanged, this,
                [this]() { pushDialToSession(); });
        connect(stream_, &lyra::ipc::HL2Stream::freqCorrectionChanged,
                this, [this](double) { pushDialToSession(); });
        // Fires after pushEffectiveTxFreq stores txFreqHz_ (mode / XIT /
        // VFO).  Catches Protocol 2 DUC if a notify raced the store.
        connect(stream_, &lyra::ipc::HL2Stream::txAnalyzerOffsetChanged,
                this, [this](int) { pushDialToSession(); });
        // This fires synchronously inside requestMox(true), before the
        // FSM advances. Cancelling here prevents even a transient TXA
        // start when the P2 connection has not been deliberately armed.
        connect(stream_, &lyra::ipc::HL2Stream::moxIntentPulse, this,
                [this]() {
                    if (!open_)
                        return;
                    if (txBenchArmed_ && txPaSettled_ &&
                        txTransportReady_ && !txFaultLatched_)
                        return;
                    if (txTransportReady_ && txBenchArmed_ &&
                        !txPaSettled_ && !txFaultLatched_) {
                        emit logLine(QStringLiteral(
                            "P2 TX: key held until PA enable has been "
                            "in receive"));
                        stream_->requestMox(false);
                        return;
                    }
                    emit logLine(txOnAirValidated_
                        ? QStringLiteral(
                              "P2 TX: key request rejected - TX transport not "
                              "ready (or a fault is latched)")
                        : QStringLiteral(
                              "P2 TX: key request rejected - arm the P2 "
                              "dummy-load interlock and verify TX transport "
                              "Ready"));
                    stream_->requestMox(false);
                });
        connect(stream_, &lyra::ipc::HL2Stream::moxActiveChanged, this,
                [this](bool on) {
                    // A paddle key was already sent (below); do not write
                    // the same key-down to the radio twice.
                    const bool sent = std::exchange(earlyKeySent_, false);
                    if (open_ && !(on && sent))
                        syncTxIntentToSession(on);
                });
        connect(stream_, &lyra::ipc::HL2Stream::p2EarlyKeyChanged, this,
                [this](bool on) {
                    earlyKeySent_ = on && open_;
                    if (open_)
                        syncTxIntentToSession(on);
                });
        connect(stream_, &lyra::ipc::HL2Stream::paEnabledChanged, this,
                [this](bool on) {
                    if (!open_ || !session_)
                        return;
                    // The T/R relay follows the PA switch, so never move it
                    // under power: changing the switch while keyed unkeys.
                    if (stream_->moxActive())
                        stream_->requestMox(false);
                    auto *s = session_;
                    QMetaObject::invokeMethod(s, [s, on]() {
                        s->setPaHold(on);
                    });
                });
        connect(stream_, &lyra::ipc::HL2Stream::txDriveLevelChanged, this,
                [this](int) {
                    if (open_ && stream_ && stream_->moxActive())
                        syncTxIntentToSession(true);
                });
        connect(stream_, &lyra::ipc::HL2Stream::tuneDriveOverrideChanged, this,
                [this]() {
                    if (open_ && stream_ && stream_->moxActive())
                        syncTxIntentToSession(true);
                });
        connect(stream_, &lyra::ipc::HL2Stream::attOnTxEnabledChanged, this,
                [this](bool) { pushAttOnTxToSession(); });
        connect(stream_, &lyra::ipc::HL2Stream::attOnTxDbChanged, this,
                [this](int) { pushAttOnTxToSession(); });
        connect(stream_, &lyra::ipc::HL2Stream::rx2GroundOnTxChanged, this,
                [this](bool) { pushRx2GroundToSession(); });
        connect(stream_, &lyra::ipc::HL2Stream::psFeedbackInputChanged,
                this, [this](int) { pushPsFeedbackToSession(); });
        connect(stream_, &lyra::ipc::HL2Stream::p2CwKeyerChanged, this,
                [this]() {
                    if (!session_ || !stream_) return;
                    auto *s = session_;
                    const auto k = stream_->p2CwKeyer();
                    QMetaObject::invokeMethod(s, [s, k]() { s->setCwKeyer(k); });
                });
        connect(stream_, &lyra::ipc::HL2Stream::micBoostChanged,
                this, [this](bool) { pushMicInputToSession(); });
        connect(stream_, &lyra::ipc::HL2Stream::lineInChanged,
                this, [this](bool) { pushMicInputToSession(); });
        connect(stream_, &lyra::ipc::HL2Stream::lineInGainDbChanged,
                this, [this](double) { pushMicInputToSession(); });
        auto pushPs = [this]() {
            if (!session_ || !stream_) return;
            const bool armed = stream_->psLiveArmed();
            const quint16 rate = rateKhz_;
            const bool subOn = stream_->subEnabled();
            auto *s = session_;
            QMetaObject::invokeMethod(s, [s, armed, rate, subOn]() {
                s->setPureSignalArmed(armed);
                // Two-ADC PS still forces the DDC0-only mask inside the
                // packet builder while transmitting. Enabling DDC1 here
                // would open the unused port during receive.
                if (s->angeliaRxSlots())
                    return;
                if (armed)
                    s->enableDdc(1, rate);
                else if (!subOn)
                    s->disableDdc(1);
            });
        };
        connect(stream_, &lyra::ipc::HL2Stream::psArmedChanged, this,
                [pushPs](bool) { pushPs(); }, Qt::QueuedConnection);
        connect(stream_, &lyra::ipc::HL2Stream::psLiveArmedChanged, this,
                [pushPs](bool) { pushPs(); }, Qt::QueuedConnection);
        connect(stream_, &lyra::ipc::HL2Stream::psAttestationChanged, this,
                [pushPs](bool) { pushPs(); }, Qt::QueuedConnection);
        pushPs();
    }

    // IQ-rate follow: the Display panel's rate switch reopens the WDSP
    // channel at the new rate (spanChanged fires); mirror it onto the
    // DDC so pitch/span stay true.  spanChanged also fires on zoom —
    // the rate comparison filters those out.
    if (engine_) {
        connect(engine_, &lyra::dsp::WdspEngine::spanChanged, this,
                [this]() {
                    if (!running_ || !engine_) return;
                    const int khz = engine_->sampleRate() / 1000;
                    if (!p2RateLegal(khz) ||
                        khz == static_cast<int>(rateKhz_)) return;
                    rateKhz_ = static_cast<quint16>(khz);
                    auto *s = session_;
                    const bool subOn =
                        stream_ && stream_->subEnabled();
                    const bool psOn = stream_ && stream_->psLiveArmed();
                    const quint32 hz = static_cast<quint32>(
                        stream_ ? corrected_freq(stream_->ddsHzForRf(
                                      stream_->rx2FreqHz()))
                                : 0);
                    QMetaObject::invokeMethod(s, [s, khz, subOn, psOn,
                                                  hz]() {
                        s->enablePrimaryRx(static_cast<quint16>(khz));
                        if (subOn)
                            s->armSubSecondaryDdcs(
                                static_cast<quint16>(khz), hz);
                        else if (psOn && !s->angeliaRxSlots())
                            s->enableDdc(1, static_cast<quint16>(khz));
                        // Let timer events delayed by the RX rebuild drain,
                        // then re-prime the still-RX TX transport.
                        QTimer::singleShot(
                            100, s,
                            [s]() { s->restartTxTransportRxState(); });
                    });
                    emit logLine(QStringLiteral(
                        "P2: DDC0 rate → %1 kHz (following engine)").arg(khz));
                });
    }

    // Auto Step 0–31: invert of HL2 Auto-LNA (ATT +3 on confirmed
    // overload, −1 toward 0 when clear). 100 ms poll; HP status ~5/s
    // so overflow is latched between ticks. MOX freezes the walker
    // (ATT-on-TX / PS coupler att own the pad while keyed).
    autoStepEnabled_ = QSettings()
                           .value(QStringLiteral("rx/autoStep"), false)
                           .toBool();
    autoStepTimer_.setInterval(100);
    connect(&autoStepTimer_, &QTimer::timeout, this,
            &P2RxBridge::onAutoStepTick);
    autoStepTimer_.start();
    autoStepHoldClock_.start();
}

P2RxBridge::~P2RxBridge() {
    // Deterministic teardown: run=0 must reach the radio before the
    // socket thread dies, so the close is a BLOCKING queued call.
    if (thread_.isRunning()) {
        auto *s = session_;
        QMetaObject::invokeMethod(s, &P2Session::close,
                                  Qt::BlockingQueuedConnection);
    }
    deactivateTxProducerSeam();
    thread_.quit();
    thread_.wait(2000);
}

QString P2RxBridge::txStatus() const {
    if (!open_) return QStringLiteral("Disconnected");
    if (txFaultLatched_)
        return QStringLiteral("FAULT: %1").arg(txStateDetail_);
    if (!running_) return QStringLiteral("Waiting for radio");
    if (!txHardwareSupported_)
        return QStringLiteral("RX only - TX hardware profile unverified");
    if (!txTransportReady_) return QStringLiteral("Priming TX transport");
    if (txTransmitting_)
        // Diagnostic tail: drive byte (0-255, the P2 HP pkt[345] value) +
        // the live DUC-IQ peak (~1.0 = full-scale).  Both maxed but low RF
        // ⇒ the shortfall is radio-side, not Lyra's drive/amplitude.
        return QStringLiteral("TX %1%2 drv=%3 iq=%4")
            .arg((txEffectiveDrive_ * 100 + 127) / 255)
            .arg(txPaEnabled_ ? QStringLiteral("% PA") : QStringLiteral("% PA off"))
            .arg(txEffectiveDrive_)
            .arg(lyra::wire::p2TxCmasterLastPeak(), 0, 'f', 2);
    // On-air-validated models key like HL2 (Enable PA + MOX + Drive) — the
    // arm is automatic, so once the transport is ready it is simply "Ready".
    if (txOnAirValidated_) return QStringLiteral("Ready");
    if (!txBenchArmed_) return QStringLiteral("Ready - RF disarmed");
    return QStringLiteral("Armed - dummy load only");
}

void P2RxBridge::syncTxIntentToSession(bool on) {
    if (!session_)
        return;
    if (on && !txHardwareSupported_)
        on = false;
    // On-air-validated models apply no extra P2 ceiling — the front-panel
    // Drive slider is the sole authority, matching HL2.  The per-rig limit
    // is kept for unvalidated (bench) models only.  Stored value untouched.
    const int limitPct = txOnAirValidated_
        ? 100 : std::clamp(txDriveLimitPercent_, 0, 100);
    const int capRaw = (limitPct * 255 + 50) / 100;
    const int drive = stream_
        ? std::min(stream_->txWireDriveByte(), capRaw) : 0;
    const bool pa = stream_ && stream_->paEnabled();
    const bool lowLevel = stream_ && stream_->xvtrSlots()
        && stream_->xvtrSlots()->disablePaForRf(stream_->txFreqHz());
    auto *s = session_;
    QMetaObject::invokeMethod(s, [s, on, pa, drive, capRaw, lowLevel]() {
        s->setDriveWithoutPa(lowLevel);
        // Enforce the drive-limit structurally in the fail-closed gate,
        // not only in this pre-clamp, so it holds for any transmit path.
        s->setTxDriveCeiling(capRaw);
        s->setTransmitIntent(on, pa, drive);
    });
}

void P2RxBridge::setTxBenchArmed(bool on) {
    if (on && (!txHardwareSupported_ || !running_ ||
               !txTransportReady_ || txFaultLatched_)) {
        emit logLine(QStringLiteral(
            "P2 TX: cannot arm - G2 hardware profile and healthy "
            "radio/transport are required"));
        emit txStateChanged();
        return;
    }
    if (on == txBenchArmed_ && (!on || txPaSettled_))
        return;
    txBenchArmed_ = on;
    txPaSettled_ = false;
    const quint32 epoch = ++txArmEpoch_;
    const bool pa = on && stream_ && stream_->paEnabled();
    auto *s = session_;
    QMetaObject::invokeMethod(s, [this, s, on, pa, epoch]() {
        s->setTxOperatorArmed(on);
        s->setPaHold(pa);
        if (!on || !pa) {
            QMetaObject::invokeMethod(this, [this, epoch, on]() {
                if (epoch == txArmEpoch_ && on)
                    txPaSettled_ = true;
            }, Qt::QueuedConnection);
            return;
        }
        // Second copy, then the key gate. A key in the same burst as
        // the first enable latches PA off for the rest of the session.
        QTimer::singleShot(200, s, [this, s, pa, epoch]() {
            s->setPaHold(pa);
            QMetaObject::invokeMethod(this, [this, epoch]() {
                noteTxPaSettled(epoch);
            }, Qt::QueuedConnection);
        });
    });
    if (!on && stream_ && stream_->moxActive())
        stream_->requestMox(false);
    emit txStateChanged();
}

void P2RxBridge::setTxDriveLimitPercent(int percent) {
    const int limited = std::clamp(percent, 1, 100);
    if (limited == txDriveLimitPercent_)
        return;
    txDriveLimitPercent_ = limited;
    QSettings().setValue(
        rigScopedKey(rigId_, QStringLiteral("p2/txDriveLimitPct")), limited);
    if (open_ && stream_ && stream_->moxActive())
        syncTxIntentToSession(true);
    emit txStateChanged();
}

void P2RxBridge::setTxAutoArm(bool on) {
    if (on == txAutoArm_)
        return;
    txAutoArm_ = on;
    QSettings().setValue(
        rigScopedKey(rigId_, QStringLiteral("p2/txAutoArm")), on);
    // If the transport is already Ready when the operator enables this,
    // arm now rather than waiting for the next connect.  setTxBenchArmed
    // re-checks the same hardware/health gate, so this is fail-closed.
    if (on && !txBenchArmed_ && txHardwareSupported_ && running_ &&
        txTransportReady_ && !txFaultLatched_)
        setTxBenchArmed(true);
    emit txStateChanged();
}

void P2RxBridge::ensurePaSettled() {
    if (paResettlePending_ || txPaSettled_ || !open_ || !session_ ||
        !txBenchArmed_ || txFaultLatched_ || txTransmitting_ ||
        !txTransportReady_)
        return;
    paResettlePending_ = true;
    const quint32 epoch = txArmEpoch_;
    const bool pa = stream_ && stream_->paEnabled();
    auto *s = session_;
    // Write PA enable now, while MOX is off, then leave it there for
    // 200 ms before the next key. Opening the gate in the same turn as
    // the write is the burst that latches the radio PA off until Stop.
    // Same order as the arm path: write, sit 200 ms, write again, then
    // open the key gate. The timer lives on the session thread; the gate
    // decision stays on the bridge.
    QMetaObject::invokeMethod(s, [this, s, pa, epoch]() {
        s->setPaHold(pa);
        QTimer::singleShot(200, s, [this, s, pa, epoch]() {
            s->setPaHold(pa);
            QMetaObject::invokeMethod(this, [this, epoch]() {
                paResettlePending_ = false;
                if (epoch != txArmEpoch_ || !open_ || !session_ ||
                    txFaultLatched_ || !txBenchArmed_ ||
                    txTransmitting_ || !txTransportReady_)
                    return;
                noteTxPaSettled(epoch);
                if (txPaSettled_)
                    paNeedsResettle_ = false;
            }, Qt::QueuedConnection);
        });
    }, Qt::QueuedConnection);
}

void P2RxBridge::recoverLocalTx() {
    if (txRecovering_ || !open_ || !session_)
        return;
    if (stream_ && stream_->moxActive()) {
        txRecovering_ = true;
        stream_->setTuneEnabled(false);
        stream_->requestMox(false);
        QTimer::singleShot(400, this, [this]() {
            txRecovering_ = false;
            recoverLocalTx();
        });
        return;
    }
    const bool sick = txFaultLatched_
        || !txTransportReady_
        || (txBenchArmed_ && !txPaSettled_);
    if (!sick)
        return;
    txRecovering_ = true;
    // A rejected desk key can leave the PA enable latched off while this
    // flag still says the settle finished. Do not write PA and open the
    // key gate in the same turn — that latches the radio PA off. The
    // transport-ready update runs ensurePaSettled, which writes the bit
    // and leaves it in receive before the next local key.
    txPaSettled_ = false;
    paNeedsResettle_ = true;
    emit logLine(QStringLiteral(
        "P2 TX: re-priming after the desk session so local Tune, "
        "2-tone, and the foot switch can key"));
    auto *s = session_;
    QMetaObject::invokeMethod(s, [s]() { s->recoverIdleTx(); },
                              Qt::QueuedConnection);
    QTimer::singleShot(800, this, [this]() { txRecovering_ = false; });
}

void P2RxBridge::maybeAutoArmTx() {
    if ((txAutoArm_ || txOnAirValidated_) && !txBenchArmed_ &&
        txTransportReady_ && txHardwareSupported_ && running_ &&
        !txFaultLatched_)
        setTxBenchArmed(true);
}

void P2RxBridge::noteTxPaSettled(quint32 epoch) {
    if (epoch != txArmEpoch_ || !open_ || !txBenchArmed_ || txFaultLatched_)
        return;
    txPaSettled_ = true;
    emit logLine(QStringLiteral(
        "P2 TX: PA enable is in receive; a key can produce RF"));
    emit txStateChanged();
}

void P2RxBridge::resetTxUiState() {
    ++txArmEpoch_;
    txBenchArmed_ = false;
    txPaSettled_ = false;
    txHardwareSupported_ = false;
    txTransportReady_ = false;
    txTransmitting_ = false;
    txPaEnabled_ = false;
    txFaultLatched_ = false;
    // These survive close() on the bridge object. A process exit clears
    // them; Stop must too, or the next Start resettles PA on top of a
    // fresh arm and the radio stays dark.
    paNeedsResettle_ = false;
    paResettlePending_ = false;
    txRecovering_ = false;
    txEffectiveDrive_ = 0;
    txStateDetail_ = QStringLiteral("Disconnected");
    ducFifoSamples_ = 0;
    pttLine_.reset();
    alexAntennaSelect_ = false;
}

// A saved PWR meter calibration (your watts / Lyra's watts) only fits the
// sensor constants it was made with.  When a radio's constants differ from
// those - a model corrected after v0.25.56, or another model picked for the
// radio - forget the calibration once.  The learned watts-cap ceilings go
// with it: they were learned from the same readings.  Full Output is the
// operator's own meter reading and stays.  Runs BEFORE setTxCalRigId ->
// loadTxPowerCal_ reads the keys.
void P2RxBridge::resetPowerCalIfRescaled(const QString &modelKey) {
    if (rigId_.isEmpty())
        return;
    QSettings qs;
    const QString basisKey =
        rigScopedKey(rigId_, QStringLiteral("p2/pwrCoupler"));
    const QString now = coupler_.basis();
    const QString was = qs.value(
        basisKey, lyra::hardware::powerCouplerBefore02557(modelKey).basis())
                            .toString();
    if (was != now) {
        for (int i = 0; i < lyra::kPaPowerBandCount; ++i) {
            const char *nm = lyra::paPowerBandName(i);
            const QString band = (nm && nm[0])
                ? QString::fromUtf8(nm) : QString::number(i);
            qs.remove(rigScopedKey(rigId_,
                QStringLiteral("meter/pwrTrim/%1").arg(i)));
            qs.setValue(rigScopedKey(rigId_,
                QStringLiteral("pa_gain/%1/capCeilRaw").arg(band)), -1);
            qs.setValue(rigScopedKey(rigId_,
                QStringLiteral("pa_gain/%1/capCeilCapW").arg(band)), -1.0);
            qs.setValue(rigScopedKey(rigId_,
                QStringLiteral("pa_gain/%1/capSettled").arg(band)), false);
        }
        qWarning("P2: power sensor values for %s changed - PWR meter "
                 "calibration and learned watts-cap levels cleared; "
                 "calibrate each band again", qPrintable(modelKey));
    }
    qs.setValue(basisKey, now);
}

void P2RxBridge::activateTxProducerSeam() {
    if (txProducerSeamActive_)
        return;

    txProducerSeamActive_ = activateP2TxCmasterProducer();
    if (txProducerSeamActive_) {
        emit logLine(QStringLiteral(
            "P2 TX: WDSP producer seam ready (48 -> 192 kHz resampler "
            "-> bounded FIFO; port 1029 starts after radio status; "
            "transmit/drive/PA remain disarmed)"));
    } else {
        emit logLine(QStringLiteral(
            "P2 TX: CMaster producer seam unavailable; TX remains disabled"));
    }
}

void P2RxBridge::deactivateTxProducerSeam() {
    if (!txProducerSeamActive_)
        return;

    // Disable acceptance before restoring the P1 callback so the dedicated
    // P2 producer cannot race P1 teardown/startup.
    deactivateP2TxCmasterProducer();
    txProducerSeamActive_ = false;
}

void P2RxBridge::pushDialToSession() {
    // open_ (not running_): safe/meaningful to push a frequency update
    // to the session as soon as it's opening, whether or not the
    // radio has confirmed the session yet (P2Session applies it on
    // its next HP tick regardless).
    if (!open_ || !stream_) return;
    const QString band =
        lyra::ui::BandMemory::bandNameFor(static_cast<int>(stream_->rx1FreqHz()));
    if (band != currentBand_) {
        currentBand_ = band;
        // Empty name = Xvtr RF (2 m / 70 cm). Ham BandMemory has no key;
        // restoring here would zero ATT / MAP. XvtrSlots owns that gain.
        if (!band.isEmpty())
            restoreFrontEndForBand(band);
        if (auto *xv = stream_->xvtrSlots())
            xv->reapplyStoredGain();
    }
    // DDC0: CTUN locks the hardware NCO at the pan centre (RIT is in
    // the WDSP shift, same as P1).  CTUN off: dial + RIT.
    quint32 rx = p2Ddc0RfHz(stream_->rx1FreqHz(),
                            stream_->ritEnabled(),
                            stream_->ritOffsetHz(),
                            stream_->ctuneCenterHz());
    // Display RF → radio IF (identity when no transverter slot matches),
    // then the existing calibration choke.
    rx = static_cast<quint32>(stream_->ddsHzForRf(rx));
    const quint32 txRf = stream_->txFreqHz();
    const quint32 txIf = stream_->ddsHzForRf(static_cast<quint32>(
        std::max(0, stream_->txDdsHzForTune(txRf))));
    rx = static_cast<quint32>(corrected_freq(static_cast<int>(rx)));
    const quint32 correctedTx =
        static_cast<quint32>(corrected_freq(static_cast<int>(txIf)));
    auto *s = session_;
    QMetaObject::invokeMethod(s, [s, rx, correctedTx]() {
        s->setDdcFrequencyHz(0, rx);
        s->setDucFrequencyHz(correctedTx);
    });
    filterRxHz_ = rx;
    filterTxHz_ = correctedTx;
    refreshFrontEndFilters();
    syncRx2Ddc();
}

int P2RxBridge::rx1Converter() const
{
    if (filterProfile_ && filterProfile_->rx2JackOnAdc2 &&
        rxInput_ == static_cast<int>(P2RxInput::Ext1) &&
        !(stream_ && stream_->diversityArmed()))
        return 1;
    return std::clamp(ddcAdc_, 0, 2);
}

void P2RxBridge::syncAutoNull()
{
    if (!stream_ || !engine_)
        return;
    lyra::dsp::AutoNull::Config c;
    c.on = open_ && stream_->diversityCapable() && stream_->diversityArmed()
        && stream_->diversityAuto();
    c.mode = stream_->diversityAutoMode();
    c.hold = stream_->diversityAutoHold();
    c.rate = static_cast<int>(rateKhz_) * 1000;
    c.lo = engine_->passbandLowHz();
    c.hi = engine_->passbandHighHz();
    c.shift = engine_->rxShiftHz();
    c.nnrSlot = engine_->nnrSlotForMode();
    autoNull_->apply(engine_->wdspNative(), c);
    const int route = trxAntenna_ * 1000 + rxInput_ * 10 + (hpfBypass_ ? 1 : 0);
    if (route != divAutoRoute_) {
        if (divAutoRoute_ >= 0)
            autoNull_->restart();
        divAutoRoute_ = route;
    }
    if (c.on != divAutoTimer_.isActive()) {
        if (c.on) divAutoTimer_.start();
        else      divAutoTimer_.stop();
    }
    const auto st = autoNull_->status();
    stream_->setDiversityAutoStatus(st.state, st.filterDb, st.gainDb,
                                    st.phaseDeg, st.usable);
}

void P2RxBridge::syncRx2Ddc()
{
    if (!open_ || !session_ || !stream_) return;
    auto *s = session_;
    if (!stream_->subEnabled()) {
        const bool ps = stream_->psLiveArmed();
        const quint16 khz = rateKhz_;
        QMetaObject::invokeMethod(s, [s, ps, khz]() {
            s->disarmSubSecondaryDdcs();
            if (ps && !s->angeliaRxSlots())
                s->enableDdc(1, khz);
        });
        return;
    }
    const quint16 khz = rateKhz_;
    const quint32 hz = static_cast<quint32>(
        corrected_freq(stream_->ddsHzForRf(stream_->rx2FreqHz())));
    QMetaObject::invokeMethod(s, [s, khz, hz]() {
        s->armSubSecondaryDdcs(khz, hz);
    });
}

void P2RxBridge::restoreFrontEndForBand(const QString &band) {
    const QString p = frontEndBandPrefix(rigId_, band);
    QSettings s;
    rxAttenuationDb_ = p.isEmpty() ? 0
        : std::clamp(s.value(p + QStringLiteral("attenuationDb"), 0).toInt(),
                     0, 31);
    ddcAdc_ = p.isEmpty() ? 0
        : std::clamp(s.value(p + QStringLiteral("ddc0Adc"), 0).toInt(), 0, 1);
    rxInput_ = clampRxInput(p.isEmpty() ? 0
        : s.value(p + QStringLiteral("rxInput"), 0).toInt());
    hpfBypass_ = !p.isEmpty() &&
        s.value(p + QStringLiteral("hpfBypass"), false).toBool();
    trxAntenna_ = clampTrxAntenna(p.isEmpty() ? defaultTrxAntenna_
        : s.value(p + QStringLiteral("trxAntenna"),
                  defaultTrxAntenna_).toInt());
    autoStepBandChange_ = true;
    autoStepHoldClock_.restart();
    pushFrontEndToSession();
    emit frontEndChanged();
}

void P2RxBridge::persistFrontEndValue(const QString &name,
                                      const QVariant &value) {
    persistFrontEndForBand(currentBand_, name, value);
}

void P2RxBridge::persistFrontEndForBand(const QString &band,
                                        const QString &name,
                                        const QVariant &value) {
    const QString p = frontEndBandPrefix(rigId_, band);
    if (!p.isEmpty()) QSettings().setValue(p + name, value);
}

void P2RxBridge::pushFrontEndToSession() {
    if (!open_ || !session_) return;
    auto *s = session_;
    const int att = rxAttenuationDb_;
    const int adc = ddcAdc_;
    const int input = rxInput_;
    const bool bypass = hpfBypass_;
    const int ant = trxAntenna_;
    QMetaObject::invokeMethod(s, [s, att, adc, input, bypass, ant]() {
        s->setAdcAttenuation(adc, att);
        if (s->angeliaRxSlots()) {
            s->setDdcAdc(2, 0);
            s->setDdcAdc(3, 1);
        } else {
            s->setDdcAdc(0, adc);
            s->setDdcAdc(1, adc);
            s->setDdcAdc(2, adc);
            s->setDdcAdc(3, adc);
        }
        s->setRxInput(static_cast<P2RxInput>(input));
        s->setHpfBypass(bypass);
        s->setTrxAntenna(ant);
    });
    refreshFrontEndFilters();
}

bool P2RxBridge::frontEndClassicHpf() const {
    return p2ProfileHasClassicHpf(filterProfile_);
}

bool P2RxBridge::frontEndOnboard() const {
    return filterProfile_ && filterProfile_->fixedTxFrontEnd;
}

int P2RxBridge::frontEndRxWordFor(quint32 hz) const {
    if (!open_ || !filterProfile_ || filterProfile_->fixedTxFrontEnd)
        return -1;
    return filterProfile_->alexRxWord(
        hz, static_cast<P2RxInput>(rxInput_), hpfBypass_);
}

int P2RxBridge::frontEndTxWordFor(quint32 hz) const {
    if (!open_ || !filterProfile_ || filterProfile_->fixedTxFrontEnd)
        return -1;
    return filterProfile_->alexTxWord(hz, trxAntenna_);
}

void P2RxBridge::refreshFrontEndFilters() {
    const bool live = open_ && filterProfile_;
    const auto in = static_cast<P2RxInput>(rxInput_);
    const QString text = live
        ? describeP2FrontEnd(filterProfile_, filterRxHz_, filterTxHz_, in,
                             hpfBypass_, trxAntenna_)
        : QString();
    const int rxw = live
        ? filterProfile_->alexRxWord(filterRxHz_, in, hpfBypass_) : 0;
    const int txw = live
        ? filterProfile_->alexTxWord(filterTxHz_, trxAntenna_) : 0;
    if (text == frontEndFilters_ && rxw == frontEndRxWord_ &&
        txw == frontEndTxWord_)
        return;
    frontEndFilters_ = text;
    frontEndRxWord_ = rxw;
    frontEndTxWord_ = txw;
    emit frontEndFiltersChanged();
}

void P2RxBridge::pushAttOnTxToSession() {
    if (!open_ || !session_ || !stream_) return;
    auto *s = session_;
    const bool en = stream_->attOnTxEnabled();
    const int db = stream_->attOnTxDb();
    QMetaObject::invokeMethod(s, [s, en, db]() { s->setAttOnTx(en, db); });
}

void P2RxBridge::pushRx2GroundToSession() {
    if (!open_ || !session_ || !stream_) return;
    auto *s = session_;
    const bool on = stream_->rx2GroundOnTx();
    QMetaObject::invokeMethod(s, [s, on]() { s->setRx2GroundOnTx(on); });
}

void P2RxBridge::pushPsFeedbackToSession() {
    if (!open_ || !session_ || !stream_) return;
    auto *s = session_;
    const int in = stream_->psFeedbackInput();
    QMetaObject::invokeMethod(s, [s, in]() { s->setPsFeedbackInput(in); });
}

void P2RxBridge::pushMicInputToSession() {
    if (!open_ || !session_ || !stream_) return;
    auto *s = session_;
    const bool boost = stream_->micBoost();
    const bool line  = stream_->lineInEffective();
    const int  gain  = stream_->lineInGainIndex();
    QMetaObject::invokeMethod(s, [s, boost, line, gain]() {
        s->setMicInput(boost, line, gain);
    });
}

void P2RxBridge::setRxAttenuationDb(int db) {
    db = std::clamp(db, 0, 31);
    if (db == rxAttenuationDb_) return;
    rxAttenuationDb_ = db;
    persistFrontEndValue(QStringLiteral("attenuationDb"), db);
    if (stream_) {
        if (auto *xv = stream_->xvtrSlots())
            xv->noteAttDb(db);
    }
    pushFrontEndToSession();
    emit frontEndChanged();
}

void P2RxBridge::setAutoStep(bool on) {
    if (on == autoStepEnabled_) return;
    autoStepEnabled_ = on;
    QSettings().setValue(QStringLiteral("rx/autoStep"), on);
    if (on) {
        autoStepBandChange_ = true;
        autoStepHoldClock_.restart();
    }
    emit frontEndChanged();
}

void P2RxBridge::onAutoStepTick() {
    if (!running_) {
        adcOverflowSeen_ = false;
        autoStepLevel_ = 0;
        return;
    }
    const bool ovBit = adcOverflowSeen_;
    adcOverflowSeen_ = false;
    const int adc = rx1Converter();
    const int peak = (adc == 0) ? adc1Peak_ : adc2Peak_;
    // Firmware that fills ADC peak: require a near-clip sample so a
    // stuck overflow *bit* on a quiet ADC cannot walk ATT to 30.
    // Firmware that leaves peak at 0: the selected-ADC bit is enough.
    const bool ov = ovBit && (peak == 0 || peak >= 30000);
    autoStepLevel_ = ov ? std::min(autoStepLevel_ + 1, 5)
                        : std::max(autoStepLevel_ - 1, 0);
    if (!autoStepEnabled_) return;
    if (stream_ && stream_->moxActive()) return;

    const bool sustained = ov && autoStepLevel_ > 3;
    const bool undo = stream_ ? stream_->autoLnaUndo() : true;
    const int holdSec = stream_ ? stream_->autoLnaHoldSec() : 4;
    const int att = rxAttenuationDb_;
    const bool adcQuiet = !ov && peak < 10000;
    if (sustained) {
        autoStepBandChange_ = false;
        if (att < 28) setRxAttenuationDb(att + 3);
        autoStepHoldClock_.restart();
    } else if (adcQuiet && att > 0) {
        setRxAttenuationDb(att - 1);
        autoStepBandChange_ = false;
    } else if (autoStepBandChange_ ||
               (undo && autoStepHoldClock_.hasExpired(holdSec * 1000))) {
        if (att > 0) setRxAttenuationDb(att - 1);
        autoStepHoldClock_.restart();
    }
}

void P2RxBridge::setDdcAdc(int adc) {
    adc = std::clamp(adc, 0, 1);
    if (adc == ddcAdc_) return;
    ddcAdc_ = adc;
    persistFrontEndValue(QStringLiteral("ddc0Adc"), adc);
    pushFrontEndToSession();
    emit frontEndChanged();
}

void P2RxBridge::setRxInput(int input) {
    input = clampRxInput(input);
    if (input == rxInput_) return;
    rxInput_ = input;
    qInfo("[ant] RX input %d (0 TRX, 1 bypass, 2 RX2/EXT1, 3 XVTR), ANT%d",
          rxInput_, trxAntenna_);
    persistFrontEndValue(QStringLiteral("rxInput"), input);
    pushFrontEndToSession();
    emit frontEndChanged();
}

void P2RxBridge::setHpfBypass(bool on) {
    if (on == hpfBypass_) return;
    hpfBypass_ = on;
    persistFrontEndValue(QStringLiteral("hpfBypass"), on);
    pushFrontEndToSession();
    emit frontEndChanged();
}

void P2RxBridge::setTrxAntenna(int ant) {
    ant = clampTrxAntenna(ant);
    if (ant == trxAntenna_) return;
    trxAntenna_ = ant;
    persistFrontEndValue(QStringLiteral("trxAntenna"), ant);
    pushFrontEndToSession();
    emit frontEndChanged();
}

void P2RxBridge::postDeskAntenna(bool alex, int count, int mask,
                                 const QString &ext1) {
    count = std::clamp(count, 0, 8);
    mask = std::clamp(mask, 0, 15);
    const bool on = alex && !running_;
    const bool changed = deskAntOn_ != on || deskAntCount_ != count
        || deskAntMask_ != mask || deskAntExt1_ != ext1;
    deskAntOn_ = on;
    deskAntCount_ = count;
    deskAntMask_ = mask;
    deskAntExt1_ = ext1;
    if (changed) emit runningChanged();
}

int P2RxBridge::trxAntennaCount() const {
    if (!running_ && deskAntOn_) return deskAntCount_;
    return lyra::hardware::trxAntennaCount(hardwareModelKey_);
}

int P2RxBridge::rxJackMask() const {
    if (!running_ && deskAntOn_) return deskAntMask_;
    return static_cast<int>(lyra::hardware::rxJackMask(hardwareModelKey_));
}

QString P2RxBridge::rxExt1Label() const {
    if (!running_ && deskAntOn_ && !deskAntExt1_.isEmpty()) return deskAntExt1_;
    return lyra::hardware::rxExt1Label(hardwareModelKey_);
}

int P2RxBridge::clampTrxAntenna(int ant) const {
    int n = trxAntennaCount();
    if (n < 1) n = 3;
    return std::clamp(ant, 1, n);
}

int P2RxBridge::clampRxInput(int input) const {
    const unsigned m = static_cast<unsigned>(rxJackMask());
    if (m == 0)
        return std::clamp(input, 0, 3);
    const int in = std::clamp(input, 0, 3);
    if (m & (1u << static_cast<unsigned>(in)))
        return in;
    for (int i = 0; i < 4; ++i) {
        if (m & (1u << static_cast<unsigned>(i)))
            return i;
    }
    return 0;
}

QStringList P2RxBridge::mapBandNames() const {
    QStringList names;
    for (const auto &b : lyra::amateurBands())
        names << QString::fromLatin1(b.name);
    return names;
}

QVariantList P2RxBridge::rxJackChoices() const {
    QVariantList out;
    const unsigned m = static_cast<unsigned>(rxJackMask());
    const QString ext1 = rxExt1Label();
    const QString labels[4] = {
        QStringLiteral("TRX"),
        QStringLiteral("BYPS"),
        ext1,
        QStringLiteral("XVTR"),
    };
    for (int i = 0; i < 4; ++i) {
        if (!(m & (1u << static_cast<unsigned>(i))))
            continue;
        QVariantMap row;
        row.insert(QStringLiteral("text"), labels[i]);
        row.insert(QStringLiteral("value"), i);
        out.append(row);
    }
    return out;
}

int P2RxBridge::antennaForBand(const QString &band) const {
    const QString p = frontEndBandPrefix(rigId_, band);
    const int stored = p.isEmpty()
        ? defaultTrxAntenna_
        : QSettings().value(p + QStringLiteral("trxAntenna"),
                            defaultTrxAntenna_).toInt();
    return clampTrxAntenna(stored);
}

int P2RxBridge::rxInputForBand(const QString &band) const {
    const QString p = frontEndBandPrefix(rigId_, band);
    const int stored = p.isEmpty()
        ? 0
        : QSettings().value(p + QStringLiteral("rxInput"), 0).toInt();
    return clampRxInput(stored);
}

void P2RxBridge::setAntennaForBand(const QString &band, int ant) {
    ant = clampTrxAntenna(ant);
    const int prev = antennaForBand(band);
    persistFrontEndForBand(band, QStringLiteral("trxAntenna"), ant);
    if (band == currentBand_ && ant != trxAntenna_) {
        trxAntenna_ = ant;
        pushFrontEndToSession();
    }
    if (prev == ant) return;
    emit frontEndChanged();
    emit bandAntennaEdited(band, ant, rxInputForBand(band));
}

void P2RxBridge::setRxInputForBand(const QString &band, int input) {
    input = clampRxInput(input);
    const int prev = rxInputForBand(band);
    persistFrontEndForBand(band, QStringLiteral("rxInput"), input);
    if (band == currentBand_ && input != rxInput_) {
        rxInput_ = input;
        pushFrontEndToSession();
    }
    if (prev == input) return;
    emit frontEndChanged();
    emit bandAntennaEdited(band, antennaForBand(band), input);
}

quint16 P2RxBridge::chooseRateKhz() {
    // Follow the engine's configured IQ rate when legal for P2 (all of
    // the engine's own rate choices are).  Anything else → normalize
    // both sides to the 192 kHz default.
    int khz = engine_ ? engine_->sampleRate() / 1000 : 192;
    if (!p2RateLegal(khz)) {
        khz = 192;
        if (engine_) engine_->setSampleRate(192000);
    }
    return static_cast<quint16>(khz);
}

void P2RxBridge::open(const QString &ip, const QString &mac,
                      const QString &boardName) {
    qWarning("[wire] P2RxBridge::open ip=%s mac=%s board=%s",
             qPrintable(ip), qPrintable(mac), qPrintable(boardName));
    if (open_) {
        if (ip_ == ip) return;
        close();
    }
    if (stream_ && stream_->isRunning()) {
        emit logLine(QStringLiteral(
            "P2: an HL2 connection is active — Close it before opening "
            "a Protocol 2 radio"));
        return;
    }

    activateTxProducerSeam();
    resetTxUiState();
    rateKhz_ = chooseRateKhz();
    // Seed DDC0 from the CTUN/dial contract (rx/freqHz persists across
    // launches; 0 only on a truly fresh install → park on 20 m).
    quint32 hz = stream_
        ? p2Ddc0RfHz(stream_->rx1FreqHz(),
                     stream_->ritEnabled(),
                     stream_->ritOffsetHz(),
                     stream_->ctuneCenterHz())
        : 0;
    if (hz == 0) hz = 14'100'000u;
    const int rxIf = stream_ ? stream_->ddsHzForRf(hz) : static_cast<int>(hz);
    const quint32 correctedHz =
        static_cast<quint32>(corrected_freq(rxIf));
    quint32 txHz = stream_ ? stream_->txFreqHz() : hz;
    if (txHz == 0) txHz = hz;
    const int txIf = stream_
        ? stream_->ddsHzForRf(static_cast<quint32>(
              std::max(0, stream_->txDdsHzForTune(txHz))))
        : static_cast<int>(txHz);
    const quint32 correctedTx =
        static_cast<quint32>(corrected_freq(txIf));

    // Rig identity (folded into RigRegistry — was a parallel
    // RadioProfileStore, docs/architecture/p2_identity_reconciliation.md
    // Part 1): its model + antenna win over the global Settings
    // defaults when the MAC is known.  ensureRig() is idempotent — the
    // caller (Settings openItem) has usually already registered this
    // rig, but the "Open at startup" path calls straight in here, so
    // this stays self-sufficient.  RadioFamily::Unknown preserves
    // whatever family is already on record rather than overwriting it
    // with a guess (this call site has no board name to derive one).
    lyra::rig::RigProfile prof;
    if (!mac.isEmpty()) {
        const QString rigId = lyra::rig::registry::ensureRig(
            mac, lyra::rig::RadioFamily::Unknown, QString(), ip);
        prof = lyra::rig::registry::rig(rigId);
        // Seed sane P2 defaults the first time this rig is opened —
        // mirrors the old RadioProfileStore::touch() seeding. Brick
        // stays BRICK-SDR; AnanP2 seeds from the discovery board name
        // (never a hardcoded Saturn board-10 default).
        bool seeded = false;
        const bool brick3Board =
            boardName.startsWith(QLatin1String("Brick3"), Qt::CaseInsensitive);
        // Brick3 was briefly auto-seeded as ANAN-100D (same wire class).
        // Promote empty or that auto default to the Brick3SDR picker row.
        if (brick3Board &&
            (prof.hardwareModelKey.isEmpty() ||
             prof.hardwareModelKey.compare(
                 QLatin1String("ANAN-100D"), Qt::CaseInsensitive) == 0)) {
            prof.hardwareModelKey = QStringLiteral("BRICK3-SDR");
            seeded = true;
        } else if (prof.hardwareModelKey.isEmpty()) {
            // BrickSDR2 reports P2 board Hermes. Seed the Hermes-class
            // Brick catalog row — never Saturn, never ANAN-100 Alex.
            if (prof.family == lyra::rig::RadioFamily::BrickP2) {
                prof.hardwareModelKey = QStringLiteral("BRICK-SDR");
                seeded = true;
            } else if (prof.family == lyra::rig::RadioFamily::AnanP2) {
                // Without a model the filter board is never driven: the
                // relays stay where the last program left them.  Use the
                // board the radio reported, else the model the operator
                // picked in Settings (stored globally when no radio row
                // was selected).
                // ANAN rigs only (Brick rigs are handled above and never
                // reach here).  Only fills a BLANK model.
                const auto *dm =
                    lyra::hardware::defaultModelForBoardName(boardName, true);
                QSettings gs;
                const QString picked =
                    gs.value(QStringLiteral("radio/hardwareModel")).toString();
                if (dm) {
                    prof.hardwareModelKey = QLatin1String(dm->key);
                    seeded = true;
                } else if (gs.contains(QStringLiteral("radio/hardwareModel")) &&
                           !picked.startsWith(QLatin1String("BRICK"),
                                              Qt::CaseInsensitive) &&
                           lyra::hardware::modelByKey(picked) &&
                           lyra::wire::p2ProfileForModel(picked)) {
                    prof.hardwareModelKey = picked;
                    seeded = true;
                }
                if (seeded)
                    emit logLine(QStringLiteral(
                        "P2: radio had no saved model — using %1 (%2)")
                        .arg(prof.hardwareModelKey,
                             dm ? QStringLiteral("board %1").arg(boardName)
                                : QStringLiteral("Settings model")));
            }
        }
        if (prof.audioRoute.isEmpty()) {
            prof.audioRoute = QStringLiteral("pc");
            seeded = true;
        }
        if (seeded) lyra::rig::registry::upsertRig(prof);
    }
    rigId_ = prof.isValid() ? prof.rigId : QString();
    // Read the limit only after resolving this radio's identity. P2 rigs
    // are not the active rig, so RigScope alone would load another radio's
    // TX ceiling.
    {
        QSettings qs;
        const QString limitKey =
            rigScopedKey(rigId_, QStringLiteral("p2/txDriveLimitPct"));
        const QString migratedKey =
            rigScopedKey(rigId_, QStringLiteral("p2/txDriveLimitPctV2"));
        int stored = qs.value(limitKey, 50).toInt();
        // v1 defaulted this to 5% so first contact was milliwatts even
        // with Drive at 100%. One-shot lift of an untouched 5% store
        // to 50% (dummy-load bench). Operator-set 50% stays 50%.
        if (stored == 5 && !qs.value(migratedKey, false).toBool()) {
            stored = 50;
            qs.setValue(limitKey, stored);
            qs.setValue(migratedKey, true);
        }
        txDriveLimitPercent_ = std::clamp(stored, 1, 100);
    }
    // One-shot: v0.25.16–0.25.31 scaled P2 TX IQ with Drive on top of HP
    // [345] (drive applied twice). Watts-cap ceilings TUN-learned under
    // that curve are wrong for unity IQ (same raw drive now gives several
    // dB more RF), so forget them once per install for this P2 rig and
    // let TUN re-learn. Same keys as HL2Stream::clearCapLearnForBand
    // (rig/<id>/pa_gain/<band>/capCeilRaw|capCeilCapW|capSettled); the
    // rig-scoped prefix keeps HL2 / P1 learn untouched. Runs BEFORE
    // setTxCalRigId → loadTxPowerCal_ reads them.
    if (!rigId_.isEmpty()) {
        QSettings qs;
        const QString doneKey =
            rigScopedKey(rigId_, QStringLiteral("p2/psUnityIqCapResetV1"));
        if (!qs.value(doneKey, false).toBool()) {
            for (int i = 0; i < lyra::kPaPowerBandCount; ++i) {
                const char *nm = lyra::paPowerBandName(i);
                const QString band = (nm && nm[0])
                    ? QString::fromUtf8(nm) : QString::number(i);
                qs.setValue(rigScopedKey(rigId_,
                    QStringLiteral("pa_gain/%1/capCeilRaw").arg(band)), -1);
                qs.setValue(rigScopedKey(rigId_,
                    QStringLiteral("pa_gain/%1/capCeilCapW").arg(band)), -1.0);
                qs.setValue(rigScopedKey(rigId_,
                    QStringLiteral("pa_gain/%1/capSettled").arg(band)), false);
            }
            qs.setValue(doneKey, true);
            qWarning("P2: unity TX IQ — learned watts-cap ceilings reset for "
                     "this rig (re-run TUN per band)");
        }
    }
    // Per-rig auto-arm preference (default off): re-applies the transient
    // bench interlock automatically once the transport reports Ready.
    txAutoArm_ = QSettings().value(
        rigScopedKey(rigId_, QStringLiteral("p2/txAutoArm")), false).toBool();

    // Per-radio audio routing — applied TRANSIENTLY (globals stay as
    // the HL2 configured them; restored at close()).  P2 profiles are
    // seeded "pc" so a Saturn just plays out the PC without touching
    // the HL2-jack setting.  route == "global" (the operator's explicit
    // "Follow global" choice) or empty (not yet seeded) both fall
    // through to the final branch below unchanged — no profile +
    // globals on the HL2 jack → warn (that path rides the P1 EP2
    // writer, which isn't running).
    if (engine_) {
        // The radio's own headphone / speaker output is available for the
        // whole session; the route decides what plays there.
        auto *sess = session_;
        engine_->setRadioAudioSink([sess](const qint16 *lr, int n) {
            sess->sendSpeakerAudio(lr, n);
        });
        applyAudioRoute(prof.isValid() ? prof.audioRoute : QString());
    }

    // Hardware model (Layer-1 catalog; Thetis comboRadioModel
    // equivalent).  Precedence: radio profile → global setting →
    // Saturn-board default (the only bench-verified P2 family).
    QString modelKey = prof.isValid() ? prof.hardwareModelKey : QString();
    if (modelKey.isEmpty() && !prof.isValid())
        modelKey = QSettings().value(QStringLiteral("radio/hardwareModel"),
                                     QStringLiteral("ANAN-G2")).toString();
    const auto *hw = lyra::hardware::modelByKey(modelKey);
    if (!hw)
        emit logLine(QStringLiteral(
            "P2: no marketed hardware model selected for this radio; "
            "model-specific telemetry and front-end control stay disabled"));
    // Saturn is the ONLY bench-verified P2 model — if the rig's own
    // recorded family says otherwise (a Brick, most likely) but we're
    // still about to apply Saturn's constants, say so instead of
    // silently treating a guess as fact (bench finding 2026-07-20).
    // Telemetry conversion constants for this session's model.
    hasVoltsAmps_ = hw && hw->hasVolts && hw->hasAmps;
    // fwd/rev -> watts sensor constants for this model.  An unrecognised
    // model gets no power path (better blank than wrong).
    hasPowerTelemetry_ = (hw != nullptr);
    coupler_ = lyra::hardware::powerCouplerFor(modelKey);
    if (hw)
        resetPowerCalIfRescaled(modelKey);
    ampVoff_ = hw ? hw->voltOff  : 360.f;
    ampSens_ = hw ? hw->voltSens : 120.f;
    meterCalOffset_ = hw ? hw->rxMeterOffset : 0.0;
    displayCalOffset_ = hw ? hw->rxDisplayOffset : 0.0;
    if (engine_) engine_->setRxDisplayCalibrationDb(displayCalOffset_);
    supplyV_ = std::numeric_limits<double>::quiet_NaN();
    paA_     = std::numeric_limits<double>::quiet_NaN();
    fwdPowerW_ = std::numeric_limits<double>::quiet_NaN();
    revPowerW_ = std::numeric_limits<double>::quiet_NaN();
    if (stream_) stream_->clearPowerTelemetry();
    modelLabel_ = hw ? QString::fromLatin1(hw->displayName) : QString();
    hardwareModelKey_ = modelKey;
    if (hw)
        emit logLine(QStringLiteral(
            "P2: hardware profile %1 — %2 ADC%3, PS peak %4%5")
            .arg(QLatin1String(hw->displayName)).arg(hw->adcCount)
            .arg(hw->mkiiBpf ? QStringLiteral(", MkII BPF") : QString())
            .arg(hw->psDefaultPeakP2)
            .arg(prof.isValid()
                     ? QStringLiteral("  [radio profile %1]").arg(prof.mac)
                     : QString()));
    if (stream_)
        stream_->setDualAdc(hw && hw->adcCount > 1);

    // TRX antenna port (ANT1/2/3): radio profile → global setting.
    const int ant = prof.isValid()
        ? prof.trxAntenna
        : std::clamp(QSettings()
                         .value(QStringLiteral("p2/trxAntenna"), 1)
                         .toInt(), 1, 3);

    // Runtime front-end policy follows the saved MARKETED model.  Board
    // id alone is insufficient (e.g. a Brick and a genuine Hermes-class
    // ANAN can share discovery identity but not front-end hardware).
    const auto *p2hw = lyra::wire::p2ProfileForModel(modelKey);
    if (stream_) {
        const bool angeliaTwo =
            p2hw && p2hw->angeliaRxDdcSlots && p2hw->adcCount > 1;
        const auto caps = lyra::rig::capabilitiesFor(
            prof.isValid() ? prof.family : lyra::rig::RadioFamily::Unknown);
        const bool familyOk = caps.diversityCapable
            || !prof.isValid()
            || prof.family == lyra::rig::RadioFamily::Unknown;
        stream_->setDiversityAutoCapable(
            engine_ && lyra::dsp::AutoNull::available(engine_->wdspNative()));
        stream_->setDiversityCapable(angeliaTwo && familyOk);
        stream_->setLineInCapable(caps.hasLineIn);
    }
    // A P2 hardware profile ungreys TX. On-air-validated models skip the
    // dummy-load arm (BrickSDR2, Brick3SDR, ANAN-10/10E, 100-line).
    txHardwareSupported_ = p2hw != nullptr;
    // On-air-validated models (BrickSDR) key like HL2 — no transient arm.
    txOnAirValidated_ = p2hw && p2hw->txOnAirValidated;
    // ANT1/2/3 + RX-only jacks (BYPS / EXT1 / XVTR) only exist when the
    // front-end word is the per-band Alex ladder — not the BrickSDR
    // fixed TX constant.
    alexAntennaSelect_ = p2hw && !p2hw->fixedTxFrontEnd;
    if (!p2hw)
        emit logLine(QStringLiteral(
            "P2: no verified antenna/filter profile for %1 — front end "
            "may not be configured correctly; verify manually")
            .arg(hw ? QLatin1String(hw->displayName) : modelKey));

    auto *s = session_;
    const quint16 rate = rateKhz_;
    defaultTrxAntenna_ = clampTrxAntenna(ant);
    currentBand_ =
        lyra::ui::BandMemory::bandNameFor(static_cast<int>(hz));
    if (!currentBand_.isEmpty())
        restoreFrontEndForBand(currentBand_);
    if (stream_) {
        if (auto *xv = stream_->xvtrSlots())
            xv->reapplyStoredGain();
    }
    const int att = rxAttenuationDb_;
    const int adc = ddcAdc_;
    const int input = rxInput_;
    const bool bypass = hpfBypass_;
    const int bandAnt = trxAntenna_;
    filterProfile_ = p2hw;
    filterRxHz_ = correctedHz;
    filterTxHz_ = correctedTx;
    refreshFrontEndFilters();
    const bool attOnTxEn = stream_ ? stream_->attOnTxEnabled() : true;
    const int attOnTxDb = stream_ ? stream_->attOnTxDb() : 31;
    const bool rx2Gnd = stream_ ? stream_->rx2GroundOnTx() : true;
    const int psExt = stream_ ? stream_->psFeedbackInput() : 0;
    const bool micBoost = stream_ && stream_->micBoost();
    const bool lineIn   = stream_ && stream_->lineInEffective();
    const int  lineGain = stream_ ? stream_->lineInGainIndex() : 23;
    auto *st = stream_;
    if (st) {
        st->setP2DrivePath(true);
        st->setP2CwHost(true);
        st->setTxCalRigId(rigId_);
    }
    if (st) {
        auto *sess = session_;
        st->bindPsAttnWriter(
            [sess](int db) {
                if (!sess) return;
                QMetaObject::invokeMethod(sess, [sess, db]() {
                    sess->setPsFeedbackAttn(db);
                });
            },
            0, 31, 0);
        if (hw)
            st->applyPsHwPeakDefault(hw->psDefaultPeakP2);
    }
    const bool divOn = st && st->diversityCapable() && st->diversityArmed();
    const bool subOn = st && st->subEnabled() && !divOn;
    const bool psOn = st && st->psLiveArmed();
    const quint32 rx2Hz = st ? st->rx2FreqHz() : 0;
    const quint8 ocBits = st
        ? static_cast<quint8>(st->ocBits() & 0x7F) : quint8(0);
    QMetaObject::invokeMethod(s, [s, ip, correctedHz, correctedTx, rate,
                                  bandAnt, p2hw,
                                  att, adc, input, bypass,
                                  attOnTxEn, attOnTxDb, rx2Gnd, psExt, st,
                                  micBoost, lineIn, lineGain,
                                  divOn, subOn, psOn, rx2Hz, ocBits]() {
        s->setTxProducerSink([](const double *iq, int samples) {
            return feedP2TxCmasterInput(iq, samples);
        });
        s->setProfile(p2hw);
        s->setTrxAntenna(bandAnt);
        s->setAdcAttenuation(adc, att);
        s->setAttOnTx(attOnTxEn, attOnTxDb);
        s->setRx2GroundOnTx(rx2Gnd);
        s->setPsFeedbackInput(psExt);
        s->setMicInput(micBoost, lineIn, lineGain);
        if (s->angeliaRxSlots()) {
            s->setDdcAdc(2, 0);
            s->setDdcAdc(3, 1);
        } else {
            s->setDdcAdc(0, adc);
            s->setDdcAdc(1, adc);
            s->setDdcAdc(2, adc);
            s->setDdcAdc(3, adc);
        }
        s->setRxInput(static_cast<P2RxInput>(input));
        s->setHpfBypass(bypass);
        s->setOcOutput(ocBits);
        s->setDdcFrequencyHz(0, correctedHz);
        // Start the DUC on the effective TX carrier, not the RX dial.
        // This matters immediately for split/VFO-B profiles; the normal
        // dial-update path continues to track later changes.
        s->setDucFrequencyHz(correctedTx);
        s->enablePrimaryRx(rate);
        if (divOn) {
            // Stores the flag.  open() has not run, so the first packet
            // already carries the overlay.
            s->setDiversityArmed(true);
        } else if (subOn) {
            s->armSubSecondaryDdcs(
                rate,
                static_cast<quint32>(corrected_freq(static_cast<int>(rx2Hz))));
        } else if (psOn && !s->angeliaRxSlots()) {
            s->enableDdc(1, rate);
        }
        s->setPureSignalArmed(psOn);
        if (st) {
            s->setWireDriveProvider([st]() {
                return st->txWireDriveByte();
            });
        }
        s->open(ip);
    });

    ip_   = ip;
    open_ = true;
    refreshFrontEndFilters();
    emit openChanged();
    emit txStateChanged();
    const int rx1Ddc = (p2hw && p2hw->angeliaRxDdcSlots) ? 2 : 0;
    emit logLine(QStringLiteral(
        "P2: opening %1 (DDC%2 @ %3 kHz, %4 Hz)")
            .arg(ip).arg(rx1Ddc).arg(rateKhz_).arg(correctedHz));
    // isRunning() stays false — and runningChanged() does NOT fire —
    // until P2Session::started() confirms the radio actually answered
    // (connected in the constructor).  See the open_/running_ split
    // in the header.
    pushDialToSession();   // refresh with RIT applied
    syncAutoNull();
}

void P2RxBridge::applyAudioRoute(const QString &route) {
    if (!engine_) return;
    if (route == QLatin1String("radio") || route == QLatin1String("hl2"))
        engine_->applyAudioRouteTransient(true, QString());
    else if (route == QLatin1String("pc"))
        engine_->applyAudioRouteTransient(false, QString());
    else                                   // follow the global choice
        engine_->restoreAudioRouteFromSettings();
}

void P2RxBridge::close() {
    if (!open_) return;
    filterProfile_ = nullptr;
    auto *s = session_;
    if (stream_) stream_->setP2CwHost(false);
    if (stream_ && stream_->moxActive())
        stream_->requestMox(false);
    // BLOCKING: callers use close() to switch wire paths (Settings
    // Close, Start-button switch to an HL2) — the IQ feed must have
    // fully stopped before the P1 EP6 thread can start feeding the
    // same router sink.  The session thread is a pure event loop, so
    // this returns in microseconds.  Main-thread-only caller (would
    // deadlock if ever called on the session thread itself).
    QMetaObject::invokeMethod(s, [s]() {
        s->setWireDriveProvider({});
        s->close();
    }, Qt::BlockingQueuedConnection);
    if (stream_) {
        stream_->bindPsAttnWriter(
            [st = stream_](int db) { st->setTxStepAttnDb(db); },
            -28, 31, 31);
        stream_->setP2DrivePath(false);
        stream_->setTxCalRigId(QString());
    }
    deactivateTxProducerSeam();
    open_    = false;
    running_ = false;
    syncAutoNull();        // stops it and blanks the readout
    autoNull_->shutdown();
    ip_.clear();
    rigId_.clear();
    hardwareModelKey_.clear();
    if (stream_) {
        stream_->refreshDualAdcFromSettings();
        stream_->setDiversityCapable(false);
        stream_->setLineInCapable(false);
    }
    modelLabel_.clear();
    supplyV_ = std::numeric_limits<double>::quiet_NaN();
    paA_     = std::numeric_limits<double>::quiet_NaN();
    fwdPowerW_ = std::numeric_limits<double>::quiet_NaN();
    revPowerW_ = std::numeric_limits<double>::quiet_NaN();
    if (stream_) stream_->clearPowerTelemetry();
    hasPowerTelemetry_ = false;
    adcOverloadTier_ = 0;
    adcOverloadMask_ = 0;
    adcOverflowSeen_ = false;
    autoStepLevel_ = 0;
    adc1Peak_ = 0;
    adc2Peak_ = 0;
    overloadDecayPackets_ = 0;
    currentBand_.clear();
    meterCalOffset_ = 0.0;
    displayCalOffset_ = 0.0;
    resetTxUiState();
    if (engine_) engine_->setRxDisplayCalibrationDb(0.0);
    if (engine_) engine_->setRadioAudioSink({});   // stop the speaker tee
    // Return audio to the persisted global route (a per-radio "pc"
    // session route may have been applied at open; the HL2's
    // configured output comes back exactly as saved).
    if (engine_) engine_->restoreAudioRouteFromSettings();
    emit runningChanged();
    emit openChanged();
    emit telemetryChanged();
    emit frontEndChanged();
    emit txStateChanged();
    refreshFrontEndFilters();   // open_ false → clears the readout
}

} // namespace lyra::wire
