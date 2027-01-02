// Lyra — lights on a MIDI controller: a button lights while its function is
// on. No Windows or GUI code, so it can be tested without hardware.
//
// The message is the button's own: same type, channel and number, value 127
// for on and 0 for off. Most controllers light their buttons that way.
#pragma once

#include "midi/MidiEngine.h"

#include <QHash>
#include <QString>

#include <functional>

namespace lyra::midi {

// What a button's light should show: 1 on, 0 off, -1 = it has no light.
int lightFor(const Mapping &m, MidiRig &rig, bool wheelsLocked);

class MidiLights {
public:
    // kind "cc" or "note", channel 0..15.  False = the send failed.
    using Send = std::function<bool(const QString &kind, int ch, int num, int val)>;

    void setClock(qint64 (*ms)()) { clock_ = ms; }

    // Send what changed.  False = a send failed.
    bool update(const QVector<Mapping> &maps, MidiRig &rig, bool wheelsLocked,
                const Send &send);
    // A message came from the controller. Remembers the channel the control
    // really uses, and lights it again: many controllers switch the light
    // themselves while you press.
    void input(const QString &kind, int ch, int num);
    // The controller sent a light message straight back. Must not be taken
    // for a press: the button could key the radio. Releases always count.
    bool isEcho(const QString &kind, int ch, int num, int val) const;
    // Everything off, e.g. before closing.
    void allOff(const Send &send);
    void forget() { sent_.clear(); }

private:
    struct Sent { int value = -1; qint64 at = 0; };
    static int key(bool note, int ch, int num) {
        return (note ? 0x1000 : 0) | (ch << 7) | num;
    }
    qint64 now() const;
    QHash<int, Sent>    sent_;
    QHash<int, int>     seen_;     // note/cc + number -> channel
    QHash<int, bool>    isNote_;   // number -> type seen, for "any"
    qint64 (*clock_)() = nullptr;
};

} // namespace lyra::midi
