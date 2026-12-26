// Lyra — keyboard shortcuts the operator assigns.
//
// A key runs the same actions as a MIDI control, through the same engine, so
// the transmit rules are shared: a held PTT key always lets go, and leaving
// Lyra drops what a key turned on.
//
// GUI thread only.  Tested without a radio by scratch/test_key_shortcuts.cpp.

#pragma once

#include "midi/MidiEngine.h"

#include <QHash>
#include <QKeyCombination>
#include <QObject>
#include <QString>
#include <QVector>

#include <memory>

class QKeyEvent;

namespace lyra::keys {

struct Shortcut {
    QKeyCombination key{Qt::Key_unknown};
    QString action = QStringLiteral("none");
    QString arg;
    double  value = 0.0;     // knob actions: the level the key sets
    bool    down  = false;   // wheel actions: turn the other way
};

QString keyName(QKeyCombination k);
// Actions that make sense on a key.
bool usableAction(const lyra::midi::Action &a);

class KeyShortcuts : public QObject {
    Q_OBJECT
public:
    explicit KeyShortcuts(std::unique_ptr<lyra::midi::MidiRig> rig,
                          QObject *parent = nullptr);
    ~KeyShortcuts() override;

    bool enabled() const { return enabled_; }
    void setEnabled(bool on);
    const QVector<Shortcut> &shortcuts() const { return list_; }
    void setShortcuts(const QVector<Shortcut> &s);        // applies and saves

    // "" = the key can be used, else why not.
    static QString refusal(QKeyCombination k, bool spaceIsPtt);
    // What the key already does in Lyra ("" = nothing).  A shortcut wins.
    static QString builtInUse(QKeyCombination k);
    static QKeyCombination comboOf(const QKeyEvent *e);

    // Key events from the main window, before any control sees them.  True =
    // used up.  `typing`: a text box has the cursor; `blocked`: a dialog or
    // menu is in front.  Releases must always be passed in.
    bool overrides(const QKeyEvent *e, bool typing, bool blocked) const;
    bool press(const QKeyEvent *e, bool typing, bool blocked);
    bool release(const QKeyEvent *e);

    // Lyra lost the keyboard: the release of a held key will not arrive.
    void releaseHeld();
    void noteMoxOff() { engine_.noteMoxOff(); }
    void shutdown();

signals:
    void changed();

private:
    int  find(QKeyCombination k) const;
    bool usable(const QKeyEvent *e, bool typing, bool blocked, int *index) const;
    void load();

    std::unique_ptr<lyra::midi::MidiRig> rig_;
    lyra::midi::MidiEngine engine_;
    QVector<Shortcut>      list_;
    // Physical key -> shortcut.  Not the key's name: letting go of Shift
    // first turns "!" into "1", and that release must still stop transmit.
    QHash<quint32, int>    held_;
    bool                   enabled_ = true;
};

} // namespace lyra::keys
