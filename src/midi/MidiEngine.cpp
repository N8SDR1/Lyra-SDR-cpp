// Lyra — MIDI controller engine.  See MidiEngine.h.

#include "midi/MidiEngine.h"

#include <QDateTime>
#include <QJsonDocument>
#include <QJsonObject>

#include <algorithm>
#include <cmath>

namespace lyra::midi {

namespace {

QVector<Action> buildActions() {
    const auto B = Kind::Button;
    const auto K = Kind::Knob;
    const auto W = Kind::Wheel;
    QVector<Action> a;
    auto add = [&a](const char *id, const char *name, Kind k, double lo = 0,
                    double hi = 0, const char *hint = "", const char *cmd = "",
                    double step = 0) {
        a.append(Action{QString::fromUtf8(id), QString::fromUtf8(name), k, lo, hi,
                        QString::fromUtf8(hint), QString::fromUtf8(cmd), step});
    };
    add("none", "(nothing)", B);
    // Tuning
    add("vfo_a_step", "Tune VFO A", W, 0, 0, "Step in Hz (blank = Lyra's step)");
    add("vfo_b_step", "Tune VFO B / RX2", W, 0, 0, "Step in Hz (blank = Lyra's step)");
    add("step_up", "Tuning step up", B);
    add("step_down", "Tuning step down", B);
    add("vfo_lock", "Lock the MIDI tuning wheels", B);
    add("vfo_copy", "VFO copy / swap", B, 0, 0, "a2b, b2a or swap");
    add("band", "Go to band", B, 0, 0, "Band, e.g. 40m");
    add("band_up", "Band up", B);
    add("band_down", "Band down", B);
    add("memory", "Recall memory", B, 0, 0, "Memory number, 1-20", "lyra_memory:");
    add("gen", "Go to GEN slot", B, 0, 0, "1, 2 or 3", "lyra_gen:");
    add("ctune", "CTUNE on / off", B, 0, 0, "", "lyra_ctune:");
    add("split", "Split on / off", B, 0, 0, "", "split_enable:0,");
    add("rx2_enable", "RX2 (SUB) on / off", B, 0, 0, "", "rx_enable:1,");
    add("rit_on", "RIT on / off", B, 0, 0, "", "rit_enable:0,");
    add("rit_zero", "RIT zero", B, 0, 0, "", "rit_offset:0,0;");
    add("rit_encoder", "RIT offset (wheel)", W, -9999, 9999,
        "Hz per click (blank = 10)", "rit_offset:0,", 10);
    add("rit_knob", "RIT offset (knob)", K, -1000, 1000, "", "rit_offset:0,");
    add("xit_on", "XIT on / off", B, 0, 0, "", "xit_enable:0,");
    add("xit_zero", "XIT zero", B, 0, 0, "", "xit_offset:0,0;");
    add("xit_encoder", "XIT offset (wheel)", W, -9999, 9999,
        "Hz per click (blank = 10)", "xit_offset:0,", 10);
    add("xit_knob", "XIT offset (knob)", K, -1000, 1000, "", "xit_offset:0,");
    // Mode and filter
    add("modulation", "Set mode", B, 0, 0,
        "usb, lsb, cwu, cwl, am, sam, fm, dsb, digu or digl");
    add("mode_next", "Next mode", B);
    add("mode_prev", "Previous mode", B);
    add("filter_narrower", "Filter narrower", B, 0, 0, "Hz per press (blank = 50)");
    add("filter_wider", "Filter wider", B, 0, 0, "Hz per press (blank = 50)");
    // Audio
    add("volume", "Volume (RX1)", K, -60, 0);
    add("rx1_volume", "RX1 volume", K, -60, 0);
    add("rx2_volume", "RX2 volume", K, -60, 0);
    add("monitor_volume", "TX monitor volume", K, -60, 0);
    add("rx1_louder", "RX1 volume up", B, 0, 0, "dB per press (blank = 3)");
    add("rx1_quieter", "RX1 volume down", B, 0, 0, "dB per press (blank = 3)");
    add("rx2_louder", "RX2 volume up", B, 0, 0, "dB per press (blank = 3)");
    add("rx2_quieter", "RX2 volume down", B, 0, 0, "dB per press (blank = 3)");
    add("mon_louder", "TX monitor volume up", B, 0, 0, "dB per press (blank = 3)");
    add("mon_quieter", "TX monitor volume down", B, 0, 0, "dB per press (blank = 3)");
    add("rx_balance", "Balance left / right", K, 40, -40, "", "rx_balance:0,0,");
    add("mute", "Mute RX1", B, 0, 0, "", "mute:");
    add("rx1_mute", "Mute RX1 (same as Mute)", B, 0, 0, "", "rx_mute:0,");
    add("rx2_mute", "Mute RX2", B, 0, 0, "", "rx_mute:1,");
    add("monitor", "TX monitor on / off", B, 0, 0, "", "mon_enable:");
    // Receive DSP
    add("noise_reduction", "NR on / off", B, 0, 0, "", "rx_nr_enable:0,");
    add("nr_mode", "NR mode", B, 0, 0, "1 to 4 (blank = next)", "lyra_nr_mode:");
    add("nnr", "NNR (neural) on / off", B, 0, 0, "", "lyra_nnr:");
    add("nnr_model", "NNR model", B, 0, 0,
        "standard or premium (blank = the other one)", "lyra_nnr_model:");
    add("noise_blanker", "NB on / off", B, 0, 0, "", "rx_nb_enable:0,");
    add("auto_notch", "ANF on / off", B, 0, 0, "", "rx_anf_enable:0,");
    add("noise_canceller", "LMS on / off", B, 0, 0, "", "rx_anc_enable:0,");
    add("apf", "APF on / off", B, 0, 0, "", "rx_apf_enable:0,");
    add("binaural", "BIN on / off", B, 0, 0, "", "rx_bin_enable:0,");
    add("notches", "Manual notches on / off", B, 0, 0, "", "rx_nf_enable:0,");
    add("squelch", "Squelch on / off", B, 0, 0, "", "sql_enable:0,");
    add("squelch_level", "Squelch level", K, -140, 0, "", "sql_level:0,");
    add("agc_gain", "AGC gain", K, 0, 120, "", "agc_gain:0,");
    add("diversity", "Diversity on / off", B, 0, 0, "", "lyra_diversity:");
    add("auto_agc", "Auto AGC on / off", B, 0, 0, "", "lyra_auto_agc:");
    add("auto_lna", "Auto LNA / attenuator on / off", B, 0, 0, "", "lyra_auto_lna:");
    add("agc_off", "AGC off", B, 0, 0, "", "agc_mode:0,off;");
    add("agc_fast", "AGC fast", B, 0, 0, "", "agc_mode:0,fast;");
    add("agc_normal", "AGC med", B, 0, 0, "", "agc_mode:0,normal;");
    add("agc_slow", "AGC slow", B, 0, 0, "", "agc_mode:0,slow;");
    add("agc_long", "AGC long (Lyra uses slow)", B, 0, 0, "", "agc_mode:0,long;");
    // Transmit
    add("ptt", "Transmit while held (PTT)", B);
    add("mox", "Transmit on / off (MOX)", B);
    add("tune", "Tune on / off", B, 0, 0, "Type hold = only while pressed");
    add("drive", "TX drive", K, 0, 100, "", "drive:0,");
    add("drive_encoder", "TX drive (wheel)", W, 0, 100,
        "Percent per click (blank = 1)", "drive:0,", 1);
    add("two_tone", "2-tone test on / off", B);
    add("mic_gain", "Mic gain", K, -20, 40, "", "lyra_mic_gain:");
    add("vox", "VOX on / off", B, 0, 0, "", "lyra_vox:");
    add("puresignal", "PureSignal on / off", B, 0, 0, "", "lyra_ps:");
    add("profile", "Load TX profile", B, 0, 0,
        "Profile name (blank = next one)", "lyra_profile:");
    add("tx_eq", "TX EQ on / off", B, 0, 0, "", "lyra_tx_eq:");
    add("combinator", "Combinator on / off", B, 0, 0, "", "lyra_combinator:");
    add("plate", "Plate on / off", B, 0, 0, "", "lyra_plate:");
    // Messages
    add("wf_id", "Waterfall ID on / off (WF-ID)", B);
    add("voice_clip", "Play voice clip", B, 0, 0, "F-key number of the clip, 1-12");
    add("message_stop", "Stop message (CW, voice, waterfall ID)", B);
    add("tune_drive", "Tune drive", K, 0, 100, "", "tune_drive:0,");
    // CW
    add("cw_speed", "CW speed (knob)", K, 5, 60, "", "cw_macros_speed:");
    add("cw_macro_speed", "CW macro speed (knob)", K, 5, 60, "", "cw_macros_speed:");
    add("cw_speed_encoder", "CW speed (wheel)", W, 5, 60,
        "WPM per click (blank = 1)", "cw_macros_speed:", 1);
    add("cw_macro", "Send CW macro", B, 0, 0, "F-key number of the macro, 1-12");
    add("cw_stop", "Stop sending CW", B, 0, 0, "", "cw_macros_stop;");
    // Open / close the panels on the top row
    add("panel_recorder", "Panel: Recorder", B, 0, 0, "", "lyra_panel:recorder;");
    add("panel_tuner", "Panel: Tuner", B, 0, 0, "", "lyra_panel:tuner;");
    add("panel_cwconsole", "Panel: CW", B, 0, 0, "", "lyra_panel:cwconsole;");
    add("panel_cwdecoder", "Panel: CW Decoder", B, 0, 0, "", "lyra_panel:cwdecoder;");
    add("panel_voicekeyer", "Panel: Voice Keyer", B, 0, 0, "", "lyra_panel:voicekeyer;");
    add("panel_freqcal", "Panel: Freq Cal", B, 0, 0, "", "lyra_panel:freqcal;");
    add("panel_ps", "Panel: PureSignal", B, 0, 0, "", "lyra_panel:ps;");
    add("panel_ampview", "Panel: Amp View", B, 0, 0, "", "lyra_panel:ampview;");
    add("panel_diversity", "Panel: Diversity", B, 0, 0, "", "lyra_panel:diversity;");
    add("panel_qrv", "Panel: QRV", B, 0, 0, "", "lyra_panel:qrv;");
    add("panel_txspeech", "Panel: TX Speech", B, 0, 0, "", "lyra_panel:txspeech;");
    add("panel_txeq", "Panel: TX EQ", B, 0, 0, "", "lyra_panel:txeq;");
    add("panel_txcombinator", "Panel: TX Combinator", B, 0, 0, "", "lyra_panel:txcombinator;");
    add("panel_txplate", "Panel: TX Plating", B, 0, 0, "", "lyra_panel:txplate;");
    add("panel_rxeq", "Panel: RX EQ", B, 0, 0, "", "lyra_panel:rxeq;");
    add("panel_swrsweep", "Panel: SWR Sweep", B, 0, 0, "", "lyra_panel:swrsweep;");
    add("panel_audioscope", "Panel: Audio Scope", B, 0, 0, "", "lyra_panel:audioscope;");
    // Display
    add("zoom", "Panadapter zoom (knob)", K, 1, 16, "", "lyra_zoom:");
    add("zoom_encoder", "Panadapter zoom (wheel)", W, 1, 16,
        "Zoom per click (blank = 0.5)", "lyra_zoom:", 0.5);
    add("zoom_in", "Zoom in (1x 2x 4x 8x 16x)", B, 0, 0, "", "lyra_zoom_step:in;");
    add("zoom_out", "Zoom out (1x 2x 4x 8x 16x)", B, 0, 0, "", "lyra_zoom_step:out;");
    add("zoom_set", "Set zoom", B, 0, 0, "Zoom, 1 to 16", "lyra_zoom:");
    // Other
    add("record", "Recording start / stop", B, 0, 0, "", "lyra_record:");
    add("replay", "Replay: go back 15 s", B, 0, 0, "", "lyra_replay;");
    add("replay_stop", "Replay: back to live", B, 0, 0, "", "lyra_replay_stop;");
    add("replay_save", "Replay: save the last 2 minutes", B, 0, 0, "", "lyra_replay_save;");
    add("clear_peaks", "Clear peak hold", B, 0, 0, "", "lyra_clear_peaks;");
    // Anything else, as a TCI command
    add("toggle", "Custom on / off command", B, 0, 0, "TCI prefix, e.g. rx_nr_enable:0,");
    add("raw", "Custom TCI command", B, 0, 0,
        "{s} = value from Min to Max, {v} = 0-127, {b} = true / false");
    return a;
}

const QVector<int> kSteps = {1, 10, 100, 500, 1000, 5000, 6250, 8333, 10000, 12500};
const QStringList kModes = {
    QStringLiteral("lsb"), QStringLiteral("usb"), QStringLiteral("cwl"),
    QStringLiteral("cwu"), QStringLiteral("am"), QStringLiteral("sam"),
    QStringLiteral("fm"), QStringLiteral("dsb"), QStringLiteral("digl"),
    QStringLiteral("digu")};

QString tf(bool b) { return b ? QStringLiteral("true") : QStringLiteral("false"); }

// Volume controls move Lyra's sliders directly, so the knob and the slider
// on screen travel together.
bool levelFor(const QString &prefix, QString *which) {
    if (prefix == QLatin1String("volume:") || prefix == QLatin1String("rx_volume:0,0,"))
        *which = QStringLiteral("rx1");
    else if (prefix == QLatin1String("rx_volume:1,0,"))
        *which = QStringLiteral("rx2");
    else if (prefix == QLatin1String("mon_volume:"))
        *which = QStringLiteral("mon");
    else
        return false;
    return true;
}

} // namespace

const QVector<Action> &actions() {
    static const QVector<Action> kA = buildActions();
    return kA;
}

const Action *findAction(const QString &id) {
    for (const Action &a : actions())
        if (a.id == id) return &a;
    return nullptr;
}

qint64 MidiEngine::now() const {
    return clock_ ? clock_() : QDateTime::currentMSecsSinceEpoch();
}

QString MidiEngine::num(double v) {
    const double r = std::round(v * 10.0) / 10.0;
    if (r == std::floor(r)) return QString::number(qint64(r));
    return QString::number(r, 'f', 1);
}

void MidiEngine::setMappings(const QVector<Mapping> &m) {
    unkey();   // a held PTT button may not be mapped any more: let go first
    maps_ = m;
    last_.clear();
}

int MidiEngine::wheelClicks(int v, const QString &mode) {
    if (mode == QLatin1String("offset"))  return v - 64;
    if (mode == QLatin1String("signmag")) return v < 64 ? v : -(v - 64);
    return v < 64 ? v : v - 128;
}

QVector<int> MidiEngine::handle(const QString &kind, int channel, int number,
                                int value) {
    QVector<int> hit;
    for (int i = 0; i < maps_.size(); ++i) {
        const Mapping &m = maps_[i];
        if (m.number != number) continue;
        if (m.type != QLatin1String("any") && m.type != kind) continue;
        if (m.channel >= 0 && m.channel != channel) continue;
        hit.append(i);
    }
    for (int i : std::as_const(hit)) {
        const Mapping m = maps_[i];
        run(m, value, value > 0);
    }
    return hit;
}

bool MidiEngine::unkey() {
    const bool tx = keyedTx_, tu = keyedTune_;
    const bool two = keyedTwo_;
    const QSet<QString> msgs = messages_;
    keyedTx_ = keyedTune_ = keyedTwo_ = heldTx_ = heldTune_ = false;
    messages_.clear();
    if (tu)  rig_->setTune(false);
    if (two) rig_->setTwoTone(false);
    if (tx)  rig_->setMox(false);
    bool stopped = false;
    for (const QString &m : msgs)
        if (rig_->stopMessage(m)) stopped = true;
    return tx || tu || two || stopped;
}

void MidiEngine::noteMoxOff() {
    if (now() - keyedAt_ < 1000) return;
    if (!heldTx_)   keyedTx_ = false;
    if (!heldTune_) keyedTune_ = false;
    keyedTwo_ = false;
    // messages_ stays: CW drops and re-keys between words, and the
    // waterfall ID comes back on its repeat timer.
}

void MidiEngine::runKey(bool pressed, bool momentary) {
    if (momentary) {
        if (pressed) {
            if (heldTx_ || rig_->mox()) return;   // already on the air
            heldTx_ = keyedTx_ = true;
            keyedAt_ = now();
            rig_->setMox(true);
        } else if (heldTx_) {
            heldTx_ = keyedTx_ = false;
            rig_->setMox(false);
        }
        return;
    }
    if (!pressed) return;
    // Keying takes a moment to show up, so trust a fresh key-down; after
    // that only what the radio reports counts (it may have been refused).
    const bool on = !(rig_->mox() || (keyedTx_ && now() - keyedAt_ < 1000));
    keyedTx_ = on;
    heldTx_ = false;
    if (on) keyedAt_ = now();
    rig_->setMox(on);
}

void MidiEngine::runTune(bool pressed, bool momentary) {
    if (momentary) {
        if (pressed) {
            if (heldTune_ || rig_->tune() || rig_->mox()) return;
            heldTune_ = keyedTune_ = true;
            keyedAt_ = now();
            rig_->setTune(true);
        } else if (heldTune_) {
            heldTune_ = keyedTune_ = false;
            rig_->setTune(false);
        }
        return;
    }
    if (!pressed) return;
    const bool on = !(rig_->tune() || (keyedTune_ && now() - keyedAt_ < 1000));
    keyedTune_ = on;
    heldTune_ = false;
    if (on) keyedAt_ = now();
    rig_->setTune(on);
}

void MidiEngine::runTwoTone() {
    const bool on = !(rig_->twoTone() || (keyedTwo_ && now() - keyedAt_ < 1000));
    if (on && (rig_->mox() || rig_->tune())) return;   // already on the air
    keyedTwo_ = on;
    if (on) keyedAt_ = now();
    rig_->setTwoTone(on);
}

void MidiEngine::runMessage(const QString &action, const QString &arg) {
    const auto wfid = QStringLiteral("wfid"), cw = QStringLiteral("cw"),
               voice = QStringLiteral("voice");
    if (action == QLatin1String("message_stop")) {
        messages_.clear();
        for (const QString &m : {wfid, cw, voice}) rig_->stopMessage(m);
        return;
    }
    if (action == QLatin1String("wf_id")) {
        if (rig_->messageActive(wfid)) {
            messages_.remove(wfid);
            rig_->stopMessage(wfid);
        } else {
            messages_.insert(wfid);
            rig_->startMessage(wfid, 0);
        }
        return;
    }
    QString n = arg.toLower();
    if (n.startsWith(QLatin1Char('f'))) n.remove(0, 1);      // "F3" is fine too
    const int fkey = n.toInt();
    if (fkey < 1 || fkey > 12) return;
    const QString what = action == QLatin1String("cw_macro") ? cw : voice;
    messages_.insert(what);
    rig_->startMessage(what, fkey);
}

void MidiEngine::runToggle(const QString &prefix) {
    const bool on = rig_->state(prefix) != QLatin1String("true");
    rig_->command(prefix + tf(on) + QLatin1Char(';'));
}

void MidiEngine::sendOnce(const Mapping &m, const QString &cmd) {
    // A resting fader repeats itself; only a new value goes out.
    const QString key = QStringLiteral("%1/%2/%3/%4/%5")
        .arg(m.type).arg(m.channel).arg(m.number).arg(m.action, m.arg);
    if (last_.value(key) == cmd) return;
    last_.insert(key, cmd);
    rig_->command(cmd);
}

void MidiEngine::runKnob(const Mapping &m, const QString &prefix, int value) {
    const double v = m.min + (m.max - m.min) * value / 127.0;
    QString which;
    if (levelFor(prefix, &which)) {
        // -60..0 is the whole slider, so a range like -60..-20 limits it.
        rig_->setLevel(which, std::clamp((v + 60.0) / 60.0, 0.0, 1.0));
        return;
    }
    const bool fine = prefix == QLatin1String("lyra_zoom:");   // 0.1 steps
    sendOnce(m, prefix + (fine ? num(v) : QString::number(qRound(v)))
                    + QLatin1Char(';'));
}

void MidiEngine::runWheel(const Mapping &m, const Action &def, int value) {
    int c = wheelClicks(value, m.mode);
    if (c == 0) return;
    if (!m.fast) c = c > 0 ? 1 : -1;
    bool ok = false;
    const double per = m.arg.trimmed().toDouble(&ok);
    const bool custom = ok && per > 0;
    if (def.command.isEmpty()) {              // VFO wheels
        if (!wheelLock_)
            rig_->tuneVfo(def.id == QLatin1String("vfo_a_step") ? 0 : 1, c,
                          custom ? int(per) : 0);
        return;
    }
    bool known = false;
    const double cur = rig_->state(def.command).toDouble(&known);
    if (!known) return;
    const double next = std::clamp(cur + c * (custom ? per : def.step),
                                   std::min(m.min, m.max), std::max(m.min, m.max));
    rig_->command(def.command + num(next) + QLatin1Char(';'));
}

void MidiEngine::runRaw(const Mapping &m, int value, bool pressed) {
    QString c = m.arg.trimmed();
    if (c.isEmpty()) return;
    if (c.contains(QLatin1String("{s}")) || c.contains(QLatin1String("{v}"))) {
        // Older mapping files give this command two receiver indexes.
        c.replace(QLatin1String("agc_gain:0,0,"), QLatin1String("agc_gain:0,"));
        const int at = int(c.indexOf(QLatin1String("{s}")));
        QString which;
        if (at > 0 && levelFor(c.left(at), &which)) {
            runKnob(m, c.left(at), value);
            return;
        }
        const double v = m.min + (m.max - m.min) * value / 127.0;
        c.replace(QLatin1String("{s}"), QString::number(qRound(v)));
        c.replace(QLatin1String("{v}"), QString::number(value));
        sendOnce(m, c);
    } else if (c.contains(QLatin1String("{b}"))) {
        rig_->command(c.replace(QLatin1String("{b}"), tf(pressed)));
    } else if (pressed) {
        rig_->command(c);
    }
}

void MidiEngine::run(const Mapping &m, int value, bool pressed) {
    const QString &a = m.action;
    const QString arg = m.arg.trimmed();
    const Action *def = findAction(a);
    if (!def || a == QLatin1String("none")) return;

    if (a == QLatin1String("ptt"))  { runKey(pressed, true);  return; }
    if (a == QLatin1String("mox"))  { runKey(pressed, false); return; }
    if (a == QLatin1String("tune")) {
        runTune(pressed, arg.compare(QLatin1String("hold"), Qt::CaseInsensitive) == 0);
        return;
    }
    // Custom commands that key the radio take the same tracked path, so
    // unplugging the controller always releases them.
    if (a == QLatin1String("toggle") || a == QLatin1String("raw")) {
        const QString head = arg.section(QLatin1Char(':'), 0, 0).trimmed().toLower();
        const bool tx = head == QLatin1String("trx");
        if (tx || head == QLatin1String("tune")) {
            bool momentary = false;
            if (a == QLatin1String("raw")) {
                momentary = arg.contains(QLatin1String("{b}"));
                if (!momentary) {          // a fixed "true" or "false" command
                    const bool want = arg.contains(QLatin1String("true"),
                                                   Qt::CaseInsensitive);
                    const bool is = tx ? (rig_->mox() || keyedTx_)
                                       : (rig_->tune() || keyedTune_);
                    if (want == is) return;
                }
            }
            if (tx) runKey(pressed, momentary);
            else    runTune(pressed, momentary);
            return;
        }
    }
    if (def->kind == Kind::Wheel) { runWheel(m, *def, value); return; }
    if (def->kind == Kind::Knob) {
        QString prefix = def->command;
        if (a == QLatin1String("volume") || a == QLatin1String("rx1_volume"))
            prefix = QStringLiteral("volume:");
        else if (a == QLatin1String("rx2_volume"))
            prefix = QStringLiteral("rx_volume:1,0,");
        else if (a == QLatin1String("monitor_volume"))
            prefix = QStringLiteral("mon_volume:");
        runKnob(m, prefix, value);
        return;
    }
    if (a == QLatin1String("raw")) { runRaw(m, value, pressed); return; }

    // Everything left is a button: act on the press only.
    if (!pressed) return;
    if (a == QLatin1String("two_tone")) { runTwoTone(); return; }
    if (a == QLatin1String("wf_id") || a == QLatin1String("cw_macro")
        || a == QLatin1String("voice_clip") || a == QLatin1String("message_stop")) {
        runMessage(a, arg);
        return;
    }
    if (a.endsWith(QLatin1String("_louder")) || a.endsWith(QLatin1String("_quieter"))) {
        const QString which = a.section(QLatin1Char('_'), 0, 0);
        const double pos = rig_->level(which);
        if (pos < 0) return;
        double db = arg.toDouble();
        if (!(db > 0)) db = 3.0;
        if (a.endsWith(QLatin1String("_quieter"))) db = -db;
        // The slider covers -60..0 dB.
        rig_->setLevel(which, std::clamp(pos + db / 60.0, 0.0, 1.0));
        return;
    }
    if (a == QLatin1String("toggle")) {
        if (!arg.isEmpty()) runToggle(arg);
    } else if (a == QLatin1String("step_up") || a == QLatin1String("step_down")) {
        const int cur = rig_->stepHz();
        int next = cur;
        if (a == QLatin1String("step_up")) {
            for (int s : kSteps)
                if (s > cur) { next = s; break; }
        } else {
            for (int s : kSteps)
                if (s < cur) next = s;
        }
        if (next != cur) rig_->setStepHz(next);
    } else if (a == QLatin1String("vfo_lock")) {
        wheelLock_ = !wheelLock_;
    } else if (a == QLatin1String("vfo_copy")) {
        const QString h = arg.toLower();
        rig_->copyVfo(h == QLatin1String("a2b") || h == QLatin1String("b2a")
                          ? h : QStringLiteral("swap"));
    } else if (a == QLatin1String("band")) {
        rig_->band(arg.toLower());
    } else if (a == QLatin1String("band_up") || a == QLatin1String("band_down")) {
        rig_->band(a.mid(5));
    } else if (a == QLatin1String("modulation")) {
        rig_->command(QStringLiteral("modulation:0,%1;")
                          .arg(arg.isEmpty() ? QStringLiteral("usb") : arg.toLower()));
    } else if (a == QLatin1String("mode_next") || a == QLatin1String("mode_prev")) {
        const bool fwd = a == QLatin1String("mode_next");
        const int i = int(kModes.indexOf(
            rig_->state(QStringLiteral("modulation:0,")).toLower()));
        const int n = int(kModes.size());
        const int j = i < 0 ? (fwd ? 0 : n - 1) : (i + (fwd ? 1 : n - 1)) % n;
        rig_->command(QStringLiteral("modulation:0,%1;").arg(kModes[j]));
    } else if (a == QLatin1String("filter_narrower") || a == QLatin1String("filter_wider")) {
        // This one reports "low,high" as its value.
        const QStringList e = rig_->state(QStringLiteral("rx_filter_band:0,"))
                                  .split(QLatin1Char(','));
        if (e.size() < 2) return;
        bool ok = false;
        int by = arg.toInt(&ok);
        if (!ok || by <= 0) by = 50;
        const int width = std::abs(e[1].toInt() - e[0].toInt())
            + (a == QLatin1String("filter_wider") ? by : -by);
        if (width >= 50)
            rig_->command(QStringLiteral("rx_filter_band:0,0,%1;").arg(width));
    } else if (def->command.endsWith(QLatin1Char(';'))) {
        rig_->command(def->command);
    } else if (!def->command.isEmpty() && !def->argHint.isEmpty()) {
        rig_->command(def->command + arg + QLatin1Char(';'));
    } else if (!def->command.isEmpty()) {
        runToggle(def->command);
    }
}

// ── mapping files ────────────────────────────────────────────────────

QJsonArray toJson(const QVector<Mapping> &maps) {
    QJsonArray out;
    for (const Mapping &m : maps) {
        QJsonObject o{{QStringLiteral("label"), m.label},
                      {QStringLiteral("type"), m.type},
                      {QStringLiteral("channel"), m.channel},
                      {QStringLiteral("number"), m.number},
                      {QStringLiteral("action"), m.action},
                      {QStringLiteral("arg"), m.arg},
                      {QStringLiteral("mode"), m.mode},
                      {QStringLiteral("min"), m.min},
                      {QStringLiteral("max"), m.max}};
        if (m.fast) o.insert(QStringLiteral("fast"), true);
        out.append(o);
    }
    return out;
}

QByteArray writeMappingFile(const QVector<Mapping> &m, const QString &name) {
    const QJsonObject o{
        {QStringLiteral("format"), QStringLiteral("tcimidi-settings")},
        {QStringLiteral("schema"), 1},
        {QStringLiteral("app_version"), QStringLiteral("Lyra")},
        {QStringLiteral("radio_app"), QStringLiteral("Lyra")},
        {QStringLiteral("exported"),
         QDateTime::currentDateTimeUtc().toString(Qt::ISODate)},
        {QStringLiteral("name"), name},
        {QStringLiteral("mappings"), toJson(m)}};
    return QJsonDocument(o).toJson(QJsonDocument::Indented);
}

MappingFile parseMappingFile(const QByteArray &json) {
    MappingFile f;
    QJsonParseError err{};
    const QJsonDocument d = QJsonDocument::fromJson(json, &err);
    if (d.isNull()) {
        f.error = QStringLiteral("The file is not valid JSON: %1").arg(err.errorString());
        return f;
    }
    QJsonArray items;
    if (d.isArray()) {
        items = d.array();
    } else {
        const QJsonObject o = d.object();
        if (o.contains(QLatin1String("format"))) {
            if (o.value(QLatin1String("format")).toString()
                != QLatin1String("tcimidi-settings")) {
                f.error = QStringLiteral("This is not a MIDI mapping file.");
                return f;
            }
            if (o.value(QLatin1String("schema")).toInt() != 1) {
                f.error = QStringLiteral("This mapping file was made by a newer "
                                         "version. Please update Lyra.");
                return f;
            }
        }
        if (!o.value(QLatin1String("mappings")).isArray()) {
            f.error = QStringLiteral("This file has no MIDI mappings in it.");
            return f;
        }
        items        = o.value(QLatin1String("mappings")).toArray();
        f.name       = o.value(QLatin1String("name")).toString();
        f.author     = o.value(QLatin1String("author")).toString();
        f.controller = o.value(QLatin1String("controller")).toString();
        f.notes      = o.value(QLatin1String("notes"))
                           .toString(o.value(QLatin1String("_comment")).toString());
    }
    int i = 0;
    for (const QJsonValue &v : std::as_const(items)) {
        ++i;
        const QJsonObject o = v.toObject();
        const int number = o.value(QLatin1String("number")).toInt(-1);
        if (number < 0 || number > 127) {
            f.skipped << QStringLiteral("entry %1: no control number").arg(i);
            continue;
        }
        Mapping m;
        m.action = o.value(QLatin1String("action")).toString(QStringLiteral("none"));
        const Action *def = findAction(m.action);
        if (!def) {
            f.skipped << QStringLiteral("entry %1: Lyra has no \"%2\" action")
                             .arg(i).arg(m.action);
            continue;
        }
        m.number = number;
        m.label  = o.value(QLatin1String("label")).toString();
        m.type   = o.value(QLatin1String("type")).toString();
        if (m.type != QLatin1String("cc") && m.type != QLatin1String("note"))
            m.type = QStringLiteral("any");
        m.channel = std::clamp(o.value(QLatin1String("channel")).toInt(-1), -1, 15);
        m.arg     = o.value(QLatin1String("arg")).toString();
        m.min     = o.value(QLatin1String("min")).toDouble(def->min);
        m.max     = o.value(QLatin1String("max")).toDouble(def->max);
        m.mode    = o.value(QLatin1String("mode")).toString();
        if (m.mode != QLatin1String("offset") && m.mode != QLatin1String("signmag"))
            m.mode = QStringLiteral("twos");
        m.fast    = o.value(QLatin1String("fast")).toBool(false);
        f.mappings.append(m);
    }
    if (f.mappings.isEmpty() && !items.isEmpty())
        f.error = QStringLiteral("None of the controls in this file could be used.");
    return f;
}

} // namespace lyra::midi
