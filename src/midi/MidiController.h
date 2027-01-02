// Lyra — MIDI controller support: the Windows MIDI input, the saved
// settings, and the link between the control engine and the radio.
//
// If the controller disappears (unplugged, powered off) while one of its
// buttons has the radio transmitting, TX and Tune are dropped.

#pragma once

#include "midi/BackgroundList.h"
#include "midi/MidiEngine.h"
#include "midi/MidiLights.h"

#include <QObject>
#include <QPointer>
#include <QString>
#include <QStringList>

#include <functional>
#include <memory>
#include <vector>

class QTimer;

namespace lyra::ipc  { class HL2Stream; }
namespace lyra::dsp  { class WdspEngine; }
namespace lyra::wire { class P2RxBridge; }

namespace lyra::ui {
class Prefs;
class TciServer;
class DeskLink;
class BandMemory;
class GenSlots;
class CwMacroModel;
class MemoryStore;
class EqModel;
class CombinatorModel;
class PlateModel;
}
namespace lyra::tx       { class VoiceKeyer; }
namespace lyra::recorder { class RecorderEngine; }
namespace lyra::profile  { class ProfileManager; }

namespace lyra::midi {

// Parts of Lyra the controller drives.  All outlive MidiController.
struct MidiTargets {
    lyra::ipc::HL2Stream   *stream = nullptr;
    lyra::dsp::WdspEngine  *engine = nullptr;
    lyra::ui::Prefs        *prefs  = nullptr;
    lyra::ui::TciServer    *tci    = nullptr;
    lyra::ui::DeskLink     *desk   = nullptr;
    lyra::ui::BandMemory   *bands  = nullptr;
    lyra::ui::GenSlots     *gen    = nullptr;
    lyra::wire::P2RxBridge *p2     = nullptr;
    std::function<void(const QString &)> togglePanel;   // dock name
    std::function<void()> saveReplay;                   // last two minutes
    // Optional: the matching actions do nothing without them.
    QPointer<lyra::ui::CwMacroModel>       cwMacros;
    QPointer<lyra::ui::MemoryStore>        memory;
    QPointer<lyra::ui::EqModel>            txEq;
    QPointer<lyra::ui::CombinatorModel>    combinator;
    QPointer<lyra::ui::PlateModel>         plate;
    QPointer<lyra::tx::VoiceKeyer>         voice;
    QPointer<lyra::recorder::RecorderEngine> recorder;
    QPointer<lyra::profile::ProfileManager>  profiles;
};

class MidiController : public QObject {
    Q_OBJECT
public:
    explicit MidiController(const MidiTargets &t, QObject *parent = nullptr);
    ~MidiController() override;

    // Ask Windows for the controllers, in the background: the first question
    // starts the Windows MIDI service, and that can take ten seconds or more.
    // devicesFound() follows.
    void scan();
    bool scanned() const { return scanned_; }
    const QStringList &found() const { return found_; }

    // The radio side on its own, for other things that press Lyra's buttons
    // (keyboard shortcuts).
    static std::unique_ptr<MidiRig> makeRig(
        const MidiTargets &t, std::function<void(const QString &)> notify,
        const QString &who = QStringLiteral("a MIDI controller"));   // for the log

    bool    enabled() const { return enabled_; }
    QString device() const  { return device_; }
    bool    isOpen() const  { return handle_ != nullptr; }
    QString statusText() const { return status_; }
    void setEnabled(bool on);
    void setDevice(const QString &name);

    const QVector<Mapping> &mappings() const { return engine_->mappings(); }
    void setMappings(const QVector<Mapping> &m);   // applies and saves

    // Light the buttons of functions that are on.  Off until asked for: not
    // every controller wants messages back.
    bool lights() const { return lightsOn_; }
    void setLights(bool on);

    // The next message is reported through learned() and not acted on.
    void setLearning(bool on);

    // Release TX and close the device.  Called before Lyra shuts down.
    void shutdown();

signals:
    void devicesFound();                           // after scan(), when the list changed
    void changed();                                // device or status changed
    void message(const QString &text);             // live monitor line
    void learned(const QString &type, int channel, int number, int value);
    void notice(const QString &text);              // for the status bar

private:
    class Rig;
    struct CallbackCtx;
    static void onWinMidi(unsigned msg, quintptr inst, quintptr p1);
    // Queued here from the Windows MIDI thread.
    Q_INVOKABLE void onMidiData(quint32 session, quint32 data);
    Q_INVOKABLE void onMidiClosed(quint32 session);
    static QStringList queryDevices();             // may block, see scan()
    void onScan(const QStringList &list, qint64 ms);
    void openDevice();                             // only right after a scan
    void closeDevice(bool lost = false);
    void deviceLost();
    void onShort(quint32 msg);
    void setStatus(const QString &s);
    void openLights();
    void closeLights(bool gone = false);
    void updateLights();
    bool sendLight(const QString &kind, int ch, int num, int val);

    MidiTargets                 t_;
    std::unique_ptr<MidiRig>    rig_;
    std::unique_ptr<MidiEngine> engine_;
    QTimer                     *poll_ = nullptr;
    std::unique_ptr<BackgroundList> search_;
    QStringList                 found_;
    bool                        scanned_ = false;
    void                       *handle_ = nullptr;   // HMIDIIN
    std::vector<std::unique_ptr<CallbackCtx>> ctx_;
    quint32                     session_ = 0;        // drops late messages
    bool                        enabled_ = false;
    MidiLights                  lights_;
    QTimer                     *lightTimer_ = nullptr;
    void                       *out_ = nullptr;      // HMIDIOUT
    bool                        lightsOn_ = false;
    bool                        learning_ = false;
    QString                     device_;
    QString                     status_;
};

} // namespace lyra::midi
