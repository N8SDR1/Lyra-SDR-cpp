// Lyra — keyboard shortcuts the operator assigns.  See KeyShortcuts.h.

#include "keys/KeyShortcuts.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QKeyEvent>
#include <QKeySequence>
#include <QSettings>

namespace lyra::keys {

using lyra::midi::Action;
using lyra::midi::Kind;
using lyra::midi::Mapping;

namespace {

const auto kKeyEnabled = QStringLiteral("keys/enabled");
const auto kKeyList    = QStringLiteral("keys/shortcuts");

bool modifierOnly(int k) {
    switch (k) {
    case Qt::Key_Shift: case Qt::Key_Control: case Qt::Key_Alt:
    case Qt::Key_AltGr: case Qt::Key_Meta: case Qt::Key_CapsLock:
    case Qt::Key_NumLock: case Qt::Key_ScrollLock:
        return true;
    default:
        return false;
    }
}

quint32 physical(const QKeyEvent *e) {
    if (e->nativeScanCode()) return e->nativeScanCode();
    if (e->nativeVirtualKey()) return 0x10000u | e->nativeVirtualKey();
    return 0x80000000u | quint32(e->key());
}

// Steps, not switches: holding the key keeps going.
bool repeats(const QString &action) {
    const Action *a = lyra::midi::findAction(action);
    return a && (a->kind == Kind::Wheel
                 || action.endsWith(QLatin1String("_louder"))
                 || action.endsWith(QLatin1String("_quieter"))
                 || action.startsWith(QLatin1String("filter_")));
}

// A key as a control the engine understands: a button, a wheel turned one
// click, or a knob that only has the one position.
Mapping toMapping(const Shortcut &s, int number) {
    Mapping m;
    m.type = QStringLiteral("note");
    m.number = number;
    m.action = s.action;
    m.arg = s.arg;
    const Action *a = lyra::midi::findAction(s.action);
    if (a && a->kind == Kind::Knob) {
        m.min = m.max = s.value;
    } else if (a) {
        m.min = a->min;
        m.max = a->max;
    }
    return m;
}

} // namespace

QString keyName(QKeyCombination k) {
    if (k.key() == Qt::Key_unknown) return {};
    return QKeySequence(k).toString(QKeySequence::NativeText);
}

bool usableAction(const Action &a) {
    return a.id != QLatin1String("none") && a.id != QLatin1String("vfo_lock");
}

KeyShortcuts::KeyShortcuts(std::unique_ptr<lyra::midi::MidiRig> rig, QObject *parent)
    : QObject(parent), rig_(std::move(rig)), engine_(rig_.get()) { load(); }

KeyShortcuts::~KeyShortcuts() { shutdown(); }

void KeyShortcuts::load() {
    QSettings s;
    enabled_ = s.value(kKeyEnabled, true).toBool();
    const auto doc = QJsonDocument::fromJson(s.value(kKeyList).toString().toUtf8());
    const QJsonArray items = doc.array();
    QVector<Shortcut> in;
    for (const QJsonValue &v : items) {
        const QJsonObject o = v.toObject();
        const QKeySequence seq = QKeySequence::fromString(
            o.value(QLatin1String("key")).toString(), QKeySequence::PortableText);
        Shortcut c;
        c.action = o.value(QLatin1String("action")).toString();
        const Action *a = lyra::midi::findAction(c.action);
        if (seq.count() != 1 || !a || !usableAction(*a)) continue;
        c.key   = seq[0];
        c.arg   = o.value(QLatin1String("arg")).toString();
        c.value = o.value(QLatin1String("value")).toDouble();
        c.down  = o.value(QLatin1String("down")).toBool();
        in.append(c);
    }
    list_ = in;
    QVector<Mapping> maps;
    for (int i = 0; i < list_.size(); ++i) maps.append(toMapping(list_[i], i));
    engine_.setMappings(maps);
}

void KeyShortcuts::setShortcuts(const QVector<Shortcut> &s) {
    held_.clear();                       // setMappings lets go of transmit
    list_ = s;
    QVector<Mapping> maps;
    QJsonArray out;
    for (int i = 0; i < list_.size(); ++i) {
        const Shortcut &c = list_[i];
        maps.append(toMapping(c, i));
        out.append(QJsonObject{
            {QStringLiteral("key"),
             QKeySequence(c.key).toString(QKeySequence::PortableText)},
            {QStringLiteral("action"), c.action},
            {QStringLiteral("arg"), c.arg},
            {QStringLiteral("value"), c.value},
            {QStringLiteral("down"), c.down}});
    }
    engine_.setMappings(maps);
    QSettings().setValue(kKeyList, QString::fromUtf8(
        QJsonDocument(out).toJson(QJsonDocument::Compact)));
    emit changed();
}

void KeyShortcuts::setEnabled(bool on) {
    if (on == enabled_) return;
    if (!on) shutdown();
    enabled_ = on;
    QSettings().setValue(kKeyEnabled, on);
    emit changed();
}

QKeyCombination KeyShortcuts::comboOf(const QKeyEvent *e) {
    // Num Lock, Caps Lock and the like are not modifiers here; the number
    // pad stays separate from the top row.
    const auto mods = e->modifiers()
        & (Qt::ShiftModifier | Qt::ControlModifier | Qt::AltModifier
           | Qt::MetaModifier | Qt::KeypadModifier);
    return QKeyCombination(mods, Qt::Key(e->key()));
}

QString KeyShortcuts::refusal(QKeyCombination k, bool spaceIsPtt) {
    const auto plain = k.keyboardModifiers() & ~Qt::KeypadModifier;
    switch (k.key()) {
    case Qt::Key_unknown:
        return tr("Windows does not give this key a name, so it cannot be used.");
    case Qt::Key_Escape: case Qt::Key_Tab: case Qt::Key_Backtab:
    case Qt::Key_Return: case Qt::Key_Enter:
        if (!(plain & ~Qt::ShiftModifier))
            return tr("Esc, Tab and Enter are needed to work the program.");
        break;
    case Qt::Key_Space:
        if (spaceIsPtt && !plain)
            return tr("Space is transmit (PTT) now. Turn that off first, or "
                      "use another key.");
        break;
    case Qt::Key_F4:
        if (plain == Qt::AltModifier) return tr("Alt+F4 closes Lyra.");
        break;
    default:
        break;
    }
    if (modifierOnly(k.key()))
        return tr("Press Ctrl, Alt or Shift together with another key.");
    return {};
}

QString KeyShortcuts::builtInUse(QKeyCombination k) {
    const auto plain = k.keyboardModifiers() & ~Qt::KeypadModifier;
    const int key = k.key();
    if (!plain) {
        if (key >= Qt::Key_F1 && key <= Qt::Key_F12)
            return tr("sends a CW macro or voice clip");
        if (key == Qt::Key_Left || key == Qt::Key_Right || key == Qt::Key_Up
            || key == Qt::Key_Down)
            return tr("tunes the VFO");
    }
    if (plain == Qt::ControlModifier) {
        if (key == Qt::Key_1 || key == Qt::Key_2) return tr("picks RX1 or RX2");
        if (key == Qt::Key_L)     return tr("locks the panels");
        if (key == Qt::Key_Comma) return tr("opens Settings");
    }
    return {};
}

int KeyShortcuts::find(QKeyCombination k) const {
    for (int i = 0; i < list_.size(); ++i)
        if (list_[i].key == k) return i;
    return -1;
}

bool KeyShortcuts::usable(const QKeyEvent *e, bool typing, bool blocked,
                          int *index) const {
    if (!enabled_ || blocked || list_.isEmpty()) return false;
    const QKeyCombination k = comboOf(e);
    // In a text box every key belongs to the text, except F-keys: they type
    // nothing, and shortcut pads often send F13 to F24.
    if (typing && !(k.key() >= Qt::Key_F1 && k.key() <= Qt::Key_F35)) return false;
    *index = find(k);
    return *index >= 0;
}

bool KeyShortcuts::overrides(const QKeyEvent *e, bool typing, bool blocked) const {
    int i = -1;
    return usable(e, typing, blocked, &i);
}

bool KeyShortcuts::press(const QKeyEvent *e, bool typing, bool blocked) {
    const quint32 phys = physical(e);
    if (e->isAutoRepeat()) {
        const auto it = held_.constFind(phys);
        if (it == held_.constEnd()) return false;
        if (repeats(list_[it.value()].action))
            engine_.handle(QStringLiteral("note"), 0, it.value(),
                           list_[it.value()].down ? 127 : 1);
        return true;
    }
    int i = -1;
    if (!usable(e, typing, blocked, &i)) return false;
    held_.insert(phys, i);
    engine_.resend();
    // 1 is "pressed" for a button and one click for a wheel; 127 is one
    // click the other way.
    engine_.handle(QStringLiteral("note"), 0, i, list_[i].down ? 127 : 1);
    return true;
}

bool KeyShortcuts::release(const QKeyEvent *e) {
    const quint32 phys = physical(e);
    const auto it = held_.constFind(phys);
    if (it == held_.constEnd()) return false;
    if (e->isAutoRepeat()) return true;      // still down
    const int i = it.value();
    held_.erase(it);
    if (i < list_.size()) {
        const Action *a = lyra::midi::findAction(list_[i].action);
        if (a && a->kind == Kind::Button)
            engine_.handle(QStringLiteral("note"), 0, i, 0);
    }
    return true;
}

void KeyShortcuts::releaseHeld() {
    const QList<int> down = held_.values();
    held_.clear();
    for (int i : down) {
        const Action *a = lyra::midi::findAction(list_.value(i).action);
        if (a && a->kind == Kind::Button)
            engine_.handle(QStringLiteral("note"), 0, i, 0);
    }
}

void KeyShortcuts::shutdown() {
    held_.clear();
    engine_.unkey();
}

} // namespace lyra::keys
