// Lyra — lights on a MIDI controller.  See MidiLights.h.

#include "midi/MidiLights.h"

#include <QDateTime>
#include <QMap>

namespace lyra::midi {

namespace {
constexpr qint64 kEchoMs = 80;
}

int lightFor(const Mapping &m, MidiRig &rig, bool wheelsLocked) {
    const QString &a = m.action;
    const QString arg = m.arg.trimmed().toLower();
    if (a == QLatin1String("ptt") || a == QLatin1String("mox")) return rig.mox();
    if (a == QLatin1String("tune"))       return rig.tune();
    if (a == QLatin1String("two_tone"))   return rig.twoTone();
    if (a == QLatin1String("vfo_lock"))   return wheelsLocked;
    if (a == QLatin1String("wf_id"))      return rig.messageActive(QStringLiteral("wfid"));
    if (a == QLatin1String("modulation")) {
        const QString now = rig.state(QStringLiteral("modulation:0,")).trimmed().toLower();
        return now.isEmpty() || arg.isEmpty() ? -1 : int(now == arg);
    }
    const Action *def = findAction(a);
    if (!def || def->kind != Kind::Button) return -1;
    if (def->command.startsWith(QLatin1String("agc_mode:0,"))) {
        const QString now = rig.state(QStringLiteral("agc_mode:0,")).trimmed().toLower();
        const QString own = def->command.mid(11).remove(QLatin1Char(';'));
        return now.isEmpty() ? -1 : int(now == own);
    }
    // On / off functions: the command is a prefix that takes true or false.
    QString prefix;
    if (def->argHint.isEmpty()) prefix = def->command;
    if (a == QLatin1String("toggle")) {
        // A typed command is asked about only when it is one of ours: for
        // others, asking could set something.
        if (arg == QLatin1String("trx:0,"))  return rig.mox();
        if (arg == QLatin1String("tune:0,")) return rig.tune();
        for (const Action &k : actions())
            if (k.kind == Kind::Button && k.argHint.isEmpty() && k.command == arg)
                prefix = arg;
    }
    if (!prefix.endsWith(QLatin1Char(',')) && !prefix.endsWith(QLatin1Char(':')))
        return -1;
    const QString v = rig.state(prefix).trimmed().toLower();
    if (v == QLatin1String("true"))  return 1;
    if (v == QLatin1String("false")) return 0;
    return -1;
}

qint64 MidiLights::now() const {
    return clock_ ? clock_() : QDateTime::currentMSecsSinceEpoch();
}

bool MidiLights::update(const QVector<Mapping> &maps, MidiRig &rig,
                        bool wheelsLocked, const Send &send) {
    // One control can have several functions: lit when any of them is on.
    QMap<int, int> want;
    for (const Mapping &m : maps) {
        const int on = lightFor(m, rig, wheelsLocked);
        if (on < 0 || m.number < 0 || m.number > 127) continue;
        const bool note = m.type == QLatin1String("note")
            || (m.type != QLatin1String("cc") && isNote_.value(m.number, true));
        const int ch = m.channel >= 0 ? (m.channel & 15)
                                      : seen_.value(key(note, 0, m.number), 0);
        const int k = key(note, ch, m.number);
        want[k] = qMax(want.value(k, 0), on);
    }
    // A control that no longer has a light goes dark.
    for (auto it = sent_.cbegin(); it != sent_.cend(); ++it)
        if (!want.contains(it.key())) want[it.key()] = 0;
    for (auto it = want.cbegin(); it != want.cend(); ++it) {
        const int v = it.value() ? 127 : 0, k = it.key();
        if (sent_.contains(k) && sent_.value(k).value == v) continue;
        sent_[k] = Sent{v, now()};
        if (!send((k & 0x1000) ? QStringLiteral("note") : QStringLiteral("cc"),
                  (k >> 7) & 15, k & 127, v))
            return false;
    }
    return true;
}

void MidiLights::input(const QString &kind, int ch, int num) {
    const bool note = kind == QLatin1String("note");
    isNote_[num] = note;
    seen_[key(note, 0, num)] = ch;
    const int k = key(note, ch, num);
    if (sent_.contains(k)) sent_[k].value = -1;   // send it again
}

bool MidiLights::isEcho(const QString &kind, int ch, int num, int val) const {
    if (val == 0) return false;
    const auto it = sent_.constFind(key(kind == QLatin1String("note"), ch, num));
    return it != sent_.cend() && it->value == val && now() - it->at < kEchoMs;
}

void MidiLights::allOff(const Send &send) {
    for (auto it = sent_.cbegin(); it != sent_.cend(); ++it)
        if (it->value != 0
            && !send((it.key() & 0x1000) ? QStringLiteral("note") : QStringLiteral("cc"),
                     (it.key() >> 7) & 15, it.key() & 127, 0))
            break;
    sent_.clear();
}

} // namespace lyra::midi
