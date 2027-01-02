// Lyra — MIDI controller engine: turns control messages into radio actions.
//
// Based on the design of TciMidi by Anthony (KG4WQP), GPL v3: the action
// list, the mapping file format and the knob / wheel / button behaviour.
//
// No Windows, GUI or radio code in here.  Everything it does to the radio
// goes through MidiRig, so it can be tested without hardware
// (scratch/test_midi_engine.cpp).  Single-threaded: GUI thread only.

#pragma once

#include <QHash>
#include <QJsonArray>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QVector>

namespace lyra::midi {

// One control on the surface and what it does.
struct Mapping {
    QString label;
    QString type = QStringLiteral("any");   // any / cc / note
    int     channel = -1;                   // 0..15, -1 = any
    int     number  = 0;                    // controller or note number
    QString action = QStringLiteral("none");
    QString arg;
    double  min = 0.0;
    double  max = 0.0;
    QString mode = QStringLiteral("twos");  // wheel encoding: twos / offset / signmag
    bool    fast = false;                   // wheel: use the step count sent
};

enum class Kind { Button, Knob, Wheel };

struct Action {
    QString id;        // stored in mapping files
    QString name;      // shown to the operator
    Kind    kind;
    double  min;
    double  max;
    QString argHint;   // "" = the action takes no setting
    QString command;   // on/off, knob, wheel and one-shot actions
    double  step;      // wheel amount per click
};

const QVector<Action> &actions();
const Action *findAction(const QString &id);

// What the engine needs from the radio.
class MidiRig {
public:
    virtual ~MidiRig() = default;
    virtual void    command(const QString &cmd) = 0;
    // Current value behind a command prefix, e.g. "rit_enable:0," gives
    // "true".  Empty when it is not known.
    virtual QString state(const QString &prefix) = 0;
    virtual bool    mox() = 0;
    virtual void    setMox(bool on) = 0;
    virtual bool    tune() = 0;
    virtual void    setTune(bool on) = 0;
    virtual void    tuneVfo(int vfo, int clicks, int stepHz) = 0;  // step 0 = Lyra's
    virtual void    copyVfo(const QString &how) = 0;               // a2b / b2a / swap
    // Transmissions that run by themselves once started.
    virtual bool    twoTone() = 0;
    virtual void    setTwoTone(bool on) = 0;
    virtual bool    messageActive(const QString &what) = 0;         // wfid / cw / voice
    virtual void    startMessage(const QString &what, int fkey) = 0;
    virtual bool    stopMessage(const QString &what) = 0;           // true = it was on
    virtual int     stepHz() = 0;
    virtual void    setStepHz(int hz) = 0;
    virtual void    setLevel(const QString &which, double pos) = 0;  // 0..1 slider
    virtual double  level(const QString &) { return -1.0; }          // < 0 = not known
    virtual void    band(const QString &name) = 0;                 // "40m", "up", "down"
};

struct MappingFile {
    QVector<Mapping> mappings;
    QStringList      skipped;
    QString          name, author, notes, controller;
    QString          error;      // set = the file could not be used
};
MappingFile parseMappingFile(const QByteArray &json);
QByteArray  writeMappingFile(const QVector<Mapping> &m, const QString &name);
QJsonArray  toJson(const QVector<Mapping> &m);

class MidiEngine {
public:
    explicit MidiEngine(MidiRig *rig) : rig_(rig) {}

    void setMappings(const QVector<Mapping> &m);
    const QVector<Mapping> &mappings() const { return maps_; }

    // One message: kind "cc" or "note".  Value 0 on a note is a release.
    // Returns the indexes of the mappings that matched.
    QVector<int> handle(const QString &kind, int channel, int number, int value);

    // Drop TX / Tune if a control on the surface turned it on.  Called when
    // the controller is unplugged, closed, or Lyra exits.  True if it acted.
    bool unkey();
    // The radio went back to receive.  Ignored within a second of a new
    // key-down: that is the end of the PREVIOUS over arriving late.
    void noteMoxOff();
    // Let the same knob value go out again.  A key that sets a level must
    // work even when the last thing it sent was that level.
    void resend() { last_.clear(); }
    void setClock(qint64 (*ms)()) { clock_ = ms; }

    bool wheelsLocked() const { return wheelLock_; }

    static int wheelClicks(int value, const QString &mode);

private:
    void run(const Mapping &m, int value, bool pressed);
    void runKey(bool pressed, bool momentary);
    void runTune(bool pressed, bool momentary);
    void runTwoTone();
    void runMessage(const QString &action, const QString &arg);
    void runKnob(const Mapping &m, const QString &prefix, int value);
    void runWheel(const Mapping &m, const Action &def, int value);
    void runRaw(const Mapping &m, int value, bool pressed);
    void runToggle(const QString &prefix);
    void sendOnce(const Mapping &m, const QString &cmd);
    static QString num(double v);
    qint64 now() const;

    MidiRig              *rig_ = nullptr;
    QVector<Mapping>      maps_;
    QHash<QString, QString> last_;      // knob -> last command sent
    bool   keyedTx_   = false;
    bool   keyedTune_ = false;
    bool   keyedTwo_  = false;
    QSet<QString> messages_;            // started here: wfid / cw / voice
    bool   heldTx_    = false;          // momentary button is down
    bool   heldTune_  = false;
    qint64 keyedAt_   = 0;
    bool   wheelLock_ = false;
    qint64 (*clock_)() = nullptr;
};

} // namespace lyra::midi
