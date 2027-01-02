// Lyra — MIDI controller support.  See MidiController.h.

#include "midi/MidiController.h"

#include "WaterfallIdController.h"
#include "bandmemory.h"
#include "bandplan.h"
#include "bands.h"
#include "combinatormodel.h"
#include "cwmacromodel.h"
#include "desk_link.h"
#include "eqmodel.h"
#include "genslots.h"
#include "hl2_stream.h"
#include "memorystore.h"
#include "platemodel.h"
#include "prefs.h"
#include "profile/ProfileManager.h"
#include "recorder/RecorderEngine.h"
#include "tci_server.h"
#include "tx/VoiceKeyer.h"
#include "vfo_snap.h"
#include "wdsp_engine.h"
#include "wire/P2RxBridge.h"

#include <QJsonDocument>
#include <QSettings>
#include <QTimer>

#include <algorithm>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmeapi.h>

namespace lyra::midi {

namespace {
constexpr int kPollMs = 500;
const auto kKeyEnabled  = QStringLiteral("midi/enabled");
const auto kKeyLights  = QStringLiteral("midi/lights");
const auto kKeyDevice   = QStringLiteral("midi/device");
const auto kKeyMappings = QStringLiteral("midi/mappings");

QString tf(bool b) { return b ? QStringLiteral("true") : QStringLiteral("false"); }

} // namespace

// Given to Windows with the open device.  Kept until the controller object
// goes away: an unplug can report "closed" once by itself and again when we
// close the port.
struct MidiController::CallbackCtx {
    MidiController *owner = nullptr;
    quint32 session = 0;
};

// ── the radio side ───────────────────────────────────────────────────

class MidiController::Rig : public MidiRig {
public:
    Rig(const MidiTargets &t, std::function<void(const QString &)> notify,
        const QString &who)
        : t_(t), notify_(std::move(notify)), who_(who) {}

    void command(const QString &cmd) override {
        const QString c = cmd.trimmed();
        if (c.startsWith(QLatin1String("lyra_"))) { own(c); return; }
        const QString head = c.section(QLatin1Char(':'), 0, 0)
                                 .remove(QLatin1Char(';')).toLower();
        const QString val = c.section(QLatin1Char(':'), 1).remove(QLatin1Char(';'))
                                .section(QLatin1Char(','), -1).trimmed().toLower();
        const bool on = val == QLatin1String("true");
        if (head == QLatin1String("rit_enable"))      t_.stream->setRitEnabled(on);
        else if (head == QLatin1String("xit_enable")) t_.stream->setXitEnabled(on);
        else if (head == QLatin1String("rit_offset")) t_.stream->setRitOffsetHz(val.toInt());
        else if (head == QLatin1String("xit_offset")) t_.stream->setXitOffsetHz(val.toInt());
        else if (head == QLatin1String("mon_enable")) t_.engine->setMonEnabled(on);
        else if (lyra::ui::TciServer::localCommandAllowed(c)) t_.tci->localCommand(c);
        else
            say(MidiController::tr("MIDI: Lyra does not act on \"%1\".").arg(head));
    }

    QString state(const QString &prefix) override {
        const QString p = prefix.toLower();
        if (p.startsWith(QLatin1String("lyra_"))) return ownState(p);
        if (p.startsWith(QLatin1String("rit_enable:"))) return tf(t_.stream->ritEnabled());
        if (p.startsWith(QLatin1String("xit_enable:"))) return tf(t_.stream->xitEnabled());
        if (p.startsWith(QLatin1String("rit_offset:")))
            return QString::number(t_.stream->ritOffsetHz());
        if (p.startsWith(QLatin1String("xit_offset:")))
            return QString::number(t_.stream->xitOffsetHz());
        if (p.startsWith(QLatin1String("mon_enable:"))) return tf(t_.engine->monEnabled());
        // "drive:0," -> ask "drive:0" -> "drive:0,50" -> "50"
        QString ask = p;
        while (ask.endsWith(QLatin1Char(',')) || ask.endsWith(QLatin1Char(':')))
            ask.chop(1);
        const QStringList r = t_.tci->localCommand(ask);
        if (r.isEmpty() || !r.first().toLower().startsWith(p)) return {};
        return r.first().mid(p.size());
    }

    bool desk() const { return t_.desk && t_.desk->deskSide(); }

    // Same rule as the on-screen MOX and Tune buttons.
    bool txAllowed() const {
        if (desk() || !t_.p2 || !t_.p2->isRunning()) return true;
        if (t_.p2->txBenchArmed() && !t_.p2->txFaultLatched()) return true;
        say(MidiController::tr("MIDI: transmit is not enabled for this radio."));
        return false;
    }

    bool mox() override {
        if (desk()) return t_.desk->moxLit() && t_.desk->deskOwnsKey();
        return t_.stream->moxActive();
    }
    void setMox(bool on) override {
        if (desk()) { t_.desk->requestRemoteMox(on); return; }
        if (on && !txAllowed()) return;
        t_.stream->keyedBy(who_);
        t_.stream->requestMox(on);
    }
    bool tune() override {
        return desk() ? t_.desk->tuneLit() : t_.stream->tuneEnabled();
    }
    void setTune(bool on) override {
        if (desk()) { t_.desk->requestRemoteTune(on); return; }
        if (!on) { t_.stream->requestMox(false); return; }
        if (!txAllowed()) return;
        t_.stream->setTuneEnabled(true);
        t_.stream->keyedBy(who_);
        t_.stream->requestMox(true);
        // Keying can be refused (TX inhibit, RX-only transverter slot).
        // Do not leave the tune tone armed for the next voice over.
        auto *st = t_.stream;
        QTimer::singleShot(1500, st, [st]() {
            if (st->tuneEnabled() && !st->moxActive()) st->setTuneEnabled(false);
        });
    }

    // ── transmissions that run by themselves ──
    bool twoTone() override {
        return desk() ? t_.desk->twoToneLit() : t_.stream->twoToneEnabled();
    }
    void setTwoTone(bool on) override {
        if (desk()) { t_.desk->requestRemoteTwoTone(on); return; }
        if (!on) {
            t_.stream->requestMox(false);
            t_.stream->setTwoToneEnabled(false);
            return;
        }
        if (!txAllowed()) return;
        t_.stream->setTwoToneEnabled(true);
        t_.stream->keyedBy(who_);
        t_.stream->requestMox(true);
        auto *st = t_.stream;           // refused: same as Tune above
        QTimer::singleShot(1500, st, [st]() {
            if (st->twoToneEnabled() && !st->moxActive()) st->setTwoToneEnabled(false);
        });
    }

    bool messageActive(const QString &what) override {
        if (what == QLatin1String("wfid")) return t_.prefs->wfIdEnabled();
        if (what == QLatin1String("cw"))
            return t_.cwMacros && t_.cwMacros->sendingIndex() >= 0;
        return t_.voice && !t_.voice->reviewing() && !t_.voice->playingId().isEmpty();
    }

    void startMessage(const QString &what, int fkey) override {
        if (desk()) {
            say(MidiController::tr("MIDI: messages are not available from a remote desk."));
            return;
        }
        if (!txAllowed()) return;
        const QString m = t_.prefs->mode().toUpper();
        if (what == QLatin1String("wfid"))    startWfId(m);
        else if (what == QLatin1String("cw")) startCw(m, fkey);
        else                                  startVoice(m, fkey);
    }

    bool stopMessage(const QString &what) override {
        const bool was = messageActive(what);
        if (what == QLatin1String("wfid")) {
            if (was) t_.prefs->setWfIdEnabled(false);
            if (auto *w = t_.stream->findChild<WaterfallIdController *>()) w->abortBurst();
        } else if (what == QLatin1String("cw")) {
            // sendingIndex is an estimate and can clear early, so abort anyway.
            if (t_.cwMacros) t_.cwMacros->stop();
        } else if (was) {
            t_.voice->stop();
        }
        return was;
    }

    void tuneVfo(int vfo, int clicks, int step) override {
        auto *st = t_.stream;
        const bool rx2  = vfo == 1 && st->subEnabled();
        const bool vfoB = vfo == 1 && !rx2;
        if (step <= 0)
            step = rx2 ? t_.prefs->vfoStepHzRx2(t_.prefs->modeRx2())
                       : t_.prefs->vfoStepHz(t_.prefs->mode());
        if (step <= 0) return;
        const qint64 stored = rx2 ? st->rx2FreqHz() : vfoB ? st->vfoBHz() : st->rx1FreqHz();
        const qint64 off = rx2 ? t_.engine->markerOffsetHzRx2()
                         : t_.engine->markerOffsetHz();
        const int dial = int(std::clamp(stored + off, qint64(0), qint64(2147483647)));
        const qint64 next = qint64(lyra::ui::nextWheelHz(
            dial, step, clicks, t_.prefs->vfoStickyWheel())) - off;
        const auto hz = quint32(std::clamp(next, qint64(0), qint64(2147483647)));
        if (rx2)       st->setRx2FreqHz(hz);
        else if (vfoB) st->setVfoBHz(hz);
        else           st->setRx1FreqHz(hz);
    }

    // Same behaviour as the 1→2 / 2→1 / ⇄ buttons on the Tuning panel.
    void copyVfo(const QString &how) override {
        auto *st = t_.stream;
        auto *pr = t_.prefs;
        const bool sub = st->subEnabled();
        const bool useRx2 = sub && !st->splitEnabled();
        if (st->splitEnabled()) st->setRptActive(false);
        const quint32 a = st->rx1FreqHz();
        const quint32 b = useRx2 ? st->rx2FreqHz() : st->vfoBHz();
        const QString modeA = pr->mode(), modeB = pr->modeRx2();
        const int bwA = pr->rxBandwidth(), bwB = pr->rx2Bandwidth();
        if (how != QLatin1String("b2a")) {
            if (useRx2) st->setRx2FreqHz(a);
            else        st->setVfoBHz(a);
        }
        if (how != QLatin1String("a2b")) st->setRx1FreqHz(b);
        if (!sub) return;
        if (how != QLatin1String("a2b")) { pr->setMode(modeB); pr->setRxBandwidth(bwB); }
        if (how != QLatin1String("b2a")) { pr->setModeRx2(modeA); pr->setRx2Bandwidth(bwA); }
    }

    int stepHz() override { return t_.prefs->vfoStepHz(t_.prefs->mode()); }
    void setStepHz(int hz) override { t_.prefs->setVfoStepHz(t_.prefs->mode(), hz); }

    void setLevel(const QString &which, double pos) override {
        if (which == QLatin1String("rx1"))      t_.engine->setVolume(pos);
        else if (which == QLatin1String("rx2")) t_.engine->setVolumeRx2(pos);
        else                                    t_.engine->setMonVolume(pos);
    }

    double level(const QString &which) override {
        if (which == QLatin1String("rx1")) return t_.engine->volume();
        if (which == QLatin1String("rx2")) return t_.engine->volumeRx2();
        return t_.engine->monVolume();
    }

    // Same behaviour as clicking a band button: the focused VFO, with its
    // stored frequency for that band.
    void band(const QString &name) override {
        auto *st = t_.stream;
        const bool rx2  = st->focusedRx() == 2 && st->subEnabled();
        const bool vfoB = st->focusedRx() == 2 && !rx2 && st->splitEnabled();
        const int cur = int(rx2 ? st->rx2FreqHz() : vfoB ? st->vfoBHz() : st->rx1FreqHz());
        const auto &list = lyra::amateurBands();
        int idx = -1;
        if (name == QLatin1String("up")) {
            for (int i = 0; i < int(list.size()); ++i)
                if (list[size_t(i)].low > cur) { idx = i; break; }
        } else if (name == QLatin1String("down")) {
            for (int i = 0; i < int(list.size()); ++i)
                if (list[size_t(i)].high < cur) idx = i;
        } else {
            for (int i = 0; i < int(list.size()); ++i)
                if (name == QLatin1String(list[size_t(i)].name)) idx = i;
            if (idx < 0)
                say(MidiController::tr("MIDI: unknown band \"%1\".").arg(name));
        }
        if (idx < 0) return;
        const lyra::Band &b = list[size_t(idx)];
        const QString key = QString::fromLatin1(b.name);
        const int f = t_.bands->recallFreq(key, cur, b.defaultHz, rx2);
        const auto hz = quint32(f > 0 ? f : b.defaultHz);
        if (rx2) {
            st->setRx2FreqHz(hz);
            t_.bands->applyRx2Band(key);
        } else if (vfoB) {
            st->setVfoBHz(hz);
        } else {
            if (t_.gen) t_.gen->deactivate();
            st->setRx1FreqHz(hz);
        }
    }

private:
    void say(const QString &text) const { if (notify_) notify_(text); }

    // The WF-ID chip's own conditions, with the reason when it refuses.
    void startWfId(const QString &mode) {
        const auto hz = qint64(t_.stream->rx1FreqHz());
        if (mode != QLatin1String("USB") && mode != QLatin1String("LSB"))
            say(MidiController::tr("MIDI: the waterfall ID needs USB or LSB."));
        else if (t_.stream->xvtrMatchingSlot(hz) < 0
                 && !lyra::ui::amateurBandContains(t_.prefs->bandPlanRegion(),
                                                   t_.prefs->bandPlanCountry(), double(hz)))
            say(MidiController::tr("MIDI: the waterfall ID only works in a ham band."));
        else if (t_.prefs->callsign().trimmed().isEmpty())
            say(MidiController::tr("MIDI: enter your callsign in Settings first."));
        else if (t_.stream->moxActive())
            say(MidiController::tr("MIDI: already transmitting."));
        else
            t_.prefs->setWfIdEnabled(true);
    }

    void startCw(const QString &mode, int fkey) {
        if (!t_.cwMacros) return;
        if (mode != QLatin1String("CWU") && mode != QLatin1String("CWL")) {
            say(MidiController::tr("MIDI: CW macros need CWU or CWL."));
            return;
        }
        const QVariantList all = t_.cwMacros->macros();
        for (const QVariant &v : all) {
            if (v.toMap().value(QStringLiteral("fkey")).toInt() != fkey) continue;
            t_.cwMacros->sendByFkey(fkey);
            return;
        }
        say(MidiController::tr("MIDI: no CW macro on F%1.").arg(fkey));
    }

    void startVoice(const QString &mode, int fkey) {
        if (!t_.voice) return;
        static const QStringList kVoice = {
            QStringLiteral("USB"), QStringLiteral("LSB"), QStringLiteral("AM"),
            QStringLiteral("SAM"), QStringLiteral("DSB"), QStringLiteral("FM")};
        if (!kVoice.contains(mode)) {
            say(MidiController::tr("MIDI: voice clips need a voice mode."));
        } else if (!t_.voice->live()) {
            say(MidiController::tr("MIDI: turn on transmit in the Voice Keyer first."));
        } else {
            t_.voice->playByFkey(fkey);
            if (t_.voice->playingId().isEmpty())
                say(MidiController::tr("MIDI: no voice clip on F%1.").arg(fkey));
        }
    }

    bool onP2() const { return t_.p2 && t_.p2->isRunning(); }

    // Lyra features TCI has no command for: "lyra_name:value;"
    void own(const QString &cmd) {
        QString c = cmd;
        if (c.endsWith(QLatin1Char(';'))) c.chop(1);
        const QString head = c.section(QLatin1Char(':'), 0, 0).mid(5);
        const QString val  = c.section(QLatin1Char(':'), 1).trimmed();   // keeps case
        const bool on = val == QLatin1String("true");
        auto *st = t_.stream;
        if (head == QLatin1String("vox"))            st->setVoxEnabled(on);
        else if (head == QLatin1String("ps"))        pureSignal(on);
        else if (head == QLatin1String("ctune"))     st->setCtuneEnabled(on);
        else if (head == QLatin1String("auto_agc"))  t_.engine->setAutoAgcThresh(on);
        else if (head == QLatin1String("auto_lna")) {
            if (onP2()) t_.p2->setAutoStep(on);
            else        st->setAutoLna(on);
        } else if (head == QLatin1String("mic_gain")) {
            if (desk()) t_.desk->setMicGainDb(val.toInt());
            else        st->setMicGainDb(val.toInt());
        } else if (head == QLatin1String("nr_mode")) {
            const int n = val.toInt();
            t_.engine->setNrMode(n >= 1 && n <= 4 ? n : t_.engine->nrMode() % 4 + 1);
        } else if (head == QLatin1String("nnr")) {
            if (on && !t_.engine->nnrAvailable())
                say(MidiController::tr("MIDI: NNR is not available."));
            else
                t_.engine->setNnrEnabled(on);
        } else if (head == QLatin1String("nnr_model")) {
            const QString w = val.toLower();          // 0 = Standard, 1 = Premium
            t_.engine->setNnrModel(w.startsWith(QLatin1Char('s')) ? 0
                                   : w.startsWith(QLatin1Char('p')) ? 1
                                   : t_.engine->nnrModel() == 0 ? 1 : 0);
        } else if (head == QLatin1String("tx_eq")) {
            if (t_.txEq) t_.txEq->setBypass(!on);
        } else if (head == QLatin1String("combinator")) {
            if (t_.combinator) t_.combinator->setBypass(!on);
        } else if (head == QLatin1String("plate")) {
            if (t_.plate) t_.plate->setBypass(!on);
        } else if (head == QLatin1String("record")) {
            if (t_.recorder && t_.recorder->isRecording() != on) t_.recorder->toggle();
        } else if (head == QLatin1String("replay")) {
            if (desk())
                say(MidiController::tr("MIDI: Replay is not available on a remote desk."));
            else if (!t_.engine->replayKept())
                say(MidiController::tr("Replay is switched off. Turn it on in "
                                       "Settings > Recording."));
            else
                t_.engine->replayPress();
        } else if (head == QLatin1String("replay_save")) {
            if (desk())
                say(MidiController::tr("MIDI: Replay is not available on a remote desk."));
            else if (t_.saveReplay)
                t_.saveReplay();
        } else if (head == QLatin1String("replay_stop")) {
            t_.engine->replayStop();
        } else if (head == QLatin1String("zoom")) {
            bool ok = false;
            const double z = val.toDouble(&ok);
            if (ok) t_.prefs->setZoom(std::clamp(z, 1.0, 16.0));
        } else if (head == QLatin1String("zoom_step")) {
            // The Display panel's preset list.
            const double cur = t_.prefs->zoom();
            double next = cur;
            if (val == QLatin1String("in")) {
                for (double z : {16.0, 8.0, 4.0, 2.0}) if (z > cur + 0.05) next = z;
            } else {
                for (double z : {1.0, 2.0, 4.0, 8.0, 16.0}) if (z < cur - 0.05) next = z;
            }
            t_.prefs->setZoom(next);
        } else if (head == QLatin1String("panel")) {
            if (t_.togglePanel) t_.togglePanel(val);
        } else if (head == QLatin1String("diversity")) {
            if (!st->diversityCapable())
                say(MidiController::tr("MIDI: this radio has no Diversity."));
            else if (!st->moxActive())
                st->setDiversityArmed(on);
        } else if (head == QLatin1String("clear_peaks")) {
            t_.prefs->requestClearPeaks();
        } else if (head == QLatin1String("memory")) {
            const int n = val.toInt();
            if (!t_.memory) return;
            if (n < 1 || n > t_.memory->count()) {
                say(MidiController::tr("MIDI: there is no memory \"%1\".").arg(val));
                return;
            }
            if (t_.gen) t_.gen->deactivate();
            t_.memory->recall(n - 1);
        } else if (head == QLatin1String("gen")) {
            const int n = val.toInt();
            if (t_.gen && n >= 1 && n <= 3) t_.gen->recall(n);
        } else if (head == QLatin1String("profile")) {
            profile(val);
        }
    }

    QString ownState(const QString &prefix) const {
        const QString h = prefix.mid(5).section(QLatin1Char(':'), 0, 0);
        if (h == QLatin1String("vox"))        return tf(t_.stream->voxEnabled());
        if (h == QLatin1String("ps"))
            return tf(desk() ? t_.stream->psLiveArmed() : t_.stream->psArmed());
        if (h == QLatin1String("zoom"))
            return QString::number(t_.prefs->zoom(), 'f', 1);
        if (h == QLatin1String("nnr"))        return tf(t_.engine->nnrEnabled());
        if (h == QLatin1String("ctune"))      return tf(t_.stream->ctuneEnabled());
        if (h == QLatin1String("diversity"))  return tf(t_.stream->diversityArmed());
        if (h == QLatin1String("auto_agc"))   return tf(t_.engine->autoAgcThresh());
        if (h == QLatin1String("auto_lna"))
            return tf(onP2() ? t_.p2->autoStep() : t_.stream->autoLna());
        if (h == QLatin1String("tx_eq"))      return tf(t_.txEq && !t_.txEq->bypass());
        if (h == QLatin1String("combinator")) return tf(t_.combinator && !t_.combinator->bypass());
        if (h == QLatin1String("plate"))      return tf(t_.plate && !t_.plate->bypass());
        if (h == QLatin1String("record"))     return tf(t_.recorder && t_.recorder->isRecording());
        return {};
    }

    void pureSignal(bool on) {
        if (desk()) { t_.desk->requestRemotePsArm(on); return; }
        if (on && !t_.stream->psAttestation()) {
            // The first ON records that a feedback coupler is fitted.  That
            // has to be a deliberate click, not a bumped button.
            say(MidiController::tr("MIDI: turn PureSignal on once on the PS panel first."));
            return;
        }
        if (on && t_.stream->psDigitalLockout()) {
            say(MidiController::tr("MIDI: PureSignal is not used in this mode."));
            return;
        }
        t_.stream->setPsArmed(on);
    }

    void profile(const QString &want) {
        if (!t_.profiles) return;
        const QStringList names = t_.profiles->names();
        if (names.isEmpty()) return;
        int i = -1;
        if (want.isEmpty()) {
            i = int((names.indexOf(t_.profiles->activeName()) + 1) % names.size());
        } else {
            for (int k = 0; k < int(names.size()); ++k)
                if (names[k].compare(want, Qt::CaseInsensitive) == 0) i = k;
        }
        if (i < 0)
            say(MidiController::tr("MIDI: there is no TX profile \"%1\".").arg(want));
        else if (!t_.profiles->loadByUser(names[i]))
            say(MidiController::tr("MIDI: the TX profile cannot change while transmitting."));
        else
            say(MidiController::tr("TX profile: %1").arg(names[i]));
    }

    MidiTargets t_;
    std::function<void(const QString &)> notify_;
    QString who_;
};

std::unique_ptr<MidiRig> MidiController::makeRig(
    const MidiTargets &t, std::function<void(const QString &)> notify,
    const QString &who) {
    return std::make_unique<Rig>(t, std::move(notify), who);
}

// ── Windows MIDI input ───────────────────────────────────────────────

MidiController::MidiController(const MidiTargets &t, QObject *parent)
    : QObject(parent), t_(t), rig_(makeRig(t, [this](const QString &m) { emit notice(m); })),
      engine_(std::make_unique<MidiEngine>(rig_.get()))
{
    QSettings s;
    device_  = s.value(kKeyDevice).toString();
    enabled_ = s.value(kKeyEnabled, false).toBool();
    const QByteArray saved = s.value(kKeyMappings).toString().toUtf8();
    if (!saved.isEmpty()) {
        const MappingFile f = parseMappingFile(saved);
        if (f.error.isEmpty()) engine_->setMappings(f.mappings);
        else qWarning("[midi] saved controls not loaded: %s", qPrintable(f.error));
    }
    connect(t_.stream, &lyra::ipc::HL2Stream::moxActiveChanged, this,
            [this](bool on) { if (!on) engine_->noteMoxOff(); });
    search_ = std::make_unique<BackgroundList>(
        &MidiController::queryDevices,
        [this](const QStringList &list, qint64 ms) { onScan(list, ms); });
    poll_ = new QTimer(this);
    poll_->setInterval(kPollMs);
    connect(poll_, &QTimer::timeout, this, &MidiController::scan);
    lightsOn_ = s.value(kKeyLights, false).toBool();
    lightTimer_ = new QTimer(this);
    lightTimer_->setInterval(150);
    connect(lightTimer_, &QTimer::timeout, this, &MidiController::updateLights);
    setStatus(enabled_ ? tr("Looking for the controller…") : tr("Off"));
    if (enabled_) {
        poll_->start();
        scan();
    }
}

MidiController::~MidiController() { shutdown(); }

void MidiController::shutdown() {
    poll_->stop();
    search_->stop();            // no reconnecting while Lyra closes
    engine_->unkey();
    closeDevice();
}

void MidiController::setLearning(bool on) {
    // Learning swallows messages, including the release of a held PTT button.
    if (on) engine_->unkey();
    learning_ = on;
}

void MidiController::scan() { search_->ask(); }

void MidiController::onScan(const QStringList &list, qint64 ms) {
    if (ms > 1000)
        qInfo("[midi] Windows took %lld ms to list the MIDI devices",
              static_cast<long long>(ms));
    const bool news = !scanned_ || list != found_;
    scanned_ = true;
    found_ = list;
    if (enabled_) {
        if (!handle_) openDevice();
        else if (!list.contains(device_)) deviceLost();
    }
    if (news) emit devicesFound();
}

QStringList MidiController::queryDevices() {
    QStringList out;
    const UINT n = ::midiInGetNumDevs();
    for (UINT i = 0; i < n; ++i) {
        MIDIINCAPSW caps{};
        if (::midiInGetDevCapsW(i, &caps, sizeof(caps)) == MMSYSERR_NOERROR)
            out << QString::fromWCharArray(caps.szPname);
        else
            out << QString();   // keep the index in step with Windows
    }
    return out;
}

void MidiController::setStatus(const QString &s) {
    if (s == status_) return;
    status_ = s;
    qInfo("[midi] %s", qPrintable(s));
    emit changed();
}

void MidiController::setEnabled(bool on) {
    if (on == enabled_) return;
    enabled_ = on;
    QSettings().setValue(kKeyEnabled, on);
    if (on) {
        setStatus(tr("Looking for the controller…"));
        poll_->start();
        scan();
    } else {
        poll_->stop();
        engine_->unkey();
        closeDevice();
        setStatus(tr("Off"));
    }
    emit changed();
}

void MidiController::setDevice(const QString &name) {
    if (name == device_) return;
    engine_->unkey();
    closeDevice();
    device_ = name;
    QSettings().setValue(kKeyDevice, name);
    if (enabled_) {
        setStatus(tr("Looking for the controller…"));
        scan();
    }
    emit changed();
}

void MidiController::setMappings(const QVector<Mapping> &m) {
    engine_->setMappings(m);
    QSettings().setValue(kKeyMappings, QString::fromUtf8(
        QJsonDocument(toJson(m)).toJson(QJsonDocument::Compact)));
    emit changed();
}

void MidiController::openDevice() {
    if (handle_) return;
    if (device_.isEmpty()) {
        setStatus(tr("Choose a controller"));
        return;
    }
    // The service is awake now, so this is quick; the number must be fresh.
    const int idx = int(queryDevices().indexOf(device_));
    if (idx < 0) {
        setStatus(tr("%1 is not connected").arg(device_));
        return;
    }
    ctx_.push_back(std::make_unique<CallbackCtx>(CallbackCtx{this, ++session_}));
    auto *ctx = ctx_.back().get();
    auto proc = [](HMIDIIN, UINT msg, DWORD_PTR inst, DWORD_PTR p1, DWORD_PTR) {
        onWinMidi(msg, inst, p1);
    };
    HMIDIIN h = nullptr;
    const MMRESULT r = ::midiInOpen(&h, UINT(idx), DWORD_PTR(+proc),
                                    DWORD_PTR(ctx), CALLBACK_FUNCTION);
    if (r != MMSYSERR_NOERROR) {
        ctx_.pop_back();
        setStatus(r == MMSYSERR_ALLOCATED
            ? tr("%1 is in use by another program").arg(device_)
            : tr("%1 could not be opened (Windows error %2)").arg(device_).arg(r));
        return;
    }
    handle_ = h;
    if (::midiInStart(h) != MMSYSERR_NOERROR) {
        closeDevice();
        setStatus(tr("%1 could not be started").arg(device_));
        return;
    }
    setStatus(tr("Connected: %1").arg(device_));
    openLights();
}

// ── Lights ───────────────────────────────────────────────────────────

void MidiController::setLights(bool on) {
    if (on == lightsOn_) return;
    lightsOn_ = on;
    QSettings().setValue(kKeyLights, on);
    if (on) openLights();
    else    closeLights();
    emit changed();
}

void MidiController::openLights() {
    if (!lightsOn_ || !handle_ || out_) return;
    // The way back to the controller has the same name, except for a second
    // port: MIDIIN2 (...) and MIDIOUT2 (...).
    QString want = device_;
    if (want.startsWith(QLatin1String("MIDIIN"))) want.replace(0, 6, QStringLiteral("MIDIOUT"));
    const UINT n = ::midiOutGetNumDevs();
    for (UINT i = 0; i < n; ++i) {
        MIDIOUTCAPSW caps{};
        if (::midiOutGetDevCapsW(i, &caps, sizeof(caps)) != MMSYSERR_NOERROR
            || QString::fromWCharArray(caps.szPname) != want)
            continue;
        HMIDIOUT h = nullptr;
        if (::midiOutOpen(&h, i, 0, 0, CALLBACK_NULL) == MMSYSERR_NOERROR) out_ = h;
        break;
    }
    if (!out_) {
        qInfo("[midi] no way to send lights to %s", qPrintable(device_));
        return;
    }
    qInfo("[midi] lights on");
    lights_.forget();
    lightTimer_->start();
    updateLights();
}

void MidiController::closeLights(bool gone) {
    lightTimer_->stop();
    if (!out_) { lights_.forget(); return; }
    if (gone) lights_.forget();
    else lights_.allOff([this](const QString &k, int c, int n, int v) {
        return sendLight(k, c, n, v);
    });
    if (out_) ::midiOutClose(static_cast<HMIDIOUT>(out_));
    out_ = nullptr;
}

bool MidiController::sendLight(const QString &kind, int ch, int num, int val) {
    if (!out_) return false;
    const DWORD status = (kind == QLatin1String("note") ? 0x90u : 0xB0u) | DWORD(ch & 15);
    return ::midiOutShortMsg(static_cast<HMIDIOUT>(out_),
                             status | DWORD(num & 127) << 8 | DWORD(val & 127) << 16)
        == MMSYSERR_NOERROR;
}

void MidiController::updateLights() {
    if (!out_) return;
    const bool ok = lights_.update(engine_->mappings(), *rig_, engine_->wheelsLocked(),
        [this](const QString &k, int c, int n, int v) { return sendLight(k, c, n, v); });
    if (!ok) {
        qWarning("[midi] lights stopped: the controller did not take a message");
        closeLights(true);
    }
}

void MidiController::closeDevice(bool lost) {
    if (!handle_) return;
    closeLights(lost);
    auto h = static_cast<HMIDIIN>(handle_);
    handle_ = nullptr;
    ++session_;                 // anything still queued is now stale
    ::midiInStop(h);
    ::midiInReset(h);
    ::midiInClose(h);
}

void MidiController::deviceLost() {
    // Transmit first, housekeeping after.
    const bool dropped = engine_->unkey();
    closeDevice(true);
    setStatus(tr("%1 is not connected").arg(device_));
    if (dropped) {
        qWarning("[midi] controller lost while keyed - TX dropped");
        emit notice(tr("MIDI controller disconnected while transmitting. TX dropped."));
    } else {
        emit notice(tr("MIDI controller disconnected."));
    }
}

void MidiController::onShort(quint32 d) {
    const int status = int(d & 0xF0), ch = int(d & 0x0F);
    const int num = int((d >> 8) & 0x7F);
    int val = int((d >> 16) & 0x7F);
    QString kind;
    if (status == 0xB0)      kind = QStringLiteral("cc");
    else if (status == 0x90) kind = QStringLiteral("note");
    else if (status == 0x80) { kind = QStringLiteral("note"); val = 0; }
    else return;
    if (out_) {
        if (lights_.isEcho(kind, ch, num, val)) return;
        lights_.input(kind, ch, num);
    }
    const QString what = QStringLiteral("%1  ch %2  #%3  value %4")
        .arg(kind == QLatin1String("cc") ? tr("Knob/wheel (CC)") : tr("Button (Note)"))
        .arg(ch + 1).arg(num).arg(val);
    if (learning_) {
        if (kind == QLatin1String("note") && val == 0) return;   // wait for a press
        learning_ = false;
        emit message(tr("%1  → learned").arg(what));
        emit learned(kind, ch, num, val);
        return;
    }
    const QVector<int> hit = engine_->handle(kind, ch, num, val);
    QStringList names;
    for (int i : hit) {
        const Action *a = findAction(engine_->mappings().value(i).action);
        if (a) names << a->name;
    }
    emit message(QStringLiteral("%1  → %2").arg(
        what, names.isEmpty() ? tr("not assigned") : names.join(QStringLiteral(", "))));
}

void MidiController::onMidiData(quint32 session, quint32 data) {
    if (handle_ && session == session_) onShort(data);
}

void MidiController::onMidiClosed(quint32 session) {
    // Our own close bumps session_ first, so this is Windows closing it.
    if (handle_ && session == session_) deviceLost();
}

// Runs on a Windows MIDI thread: hand the message to the GUI thread and
// return.
void MidiController::onWinMidi(unsigned msg, quintptr inst, quintptr p1) {
    auto *ctx = reinterpret_cast<CallbackCtx *>(inst);
    if (!ctx) return;
    if (msg == MIM_DATA) {
        QMetaObject::invokeMethod(ctx->owner, "onMidiData", Qt::QueuedConnection,
                                  Q_ARG(quint32, ctx->session),
                                  Q_ARG(quint32, quint32(p1)));
    } else if (msg == MIM_CLOSE) {
        // Also sent when Windows closes the port because the device went away.
        QMetaObject::invokeMethod(ctx->owner, "onMidiClosed", Qt::QueuedConnection,
                                  Q_ARG(quint32, ctx->session));
    }
}

} // namespace lyra::midi
