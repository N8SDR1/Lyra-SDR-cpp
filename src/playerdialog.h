// Lyra — Session player (Recorder panel → Play).
//
// Plays a recorded session: the receive audio on a PC sound device, with the
// panadapter snapshots changing in step.  It never touches the radio's audio
// or transmit paths, and playback stops as soon as Lyra transmits.
//
// A QDialog on purpose: the app-wide Space-to-talk key ignores dialogs, so
// Space here is play / pause and cannot key the radio.

#pragma once

#include "recorder/SessionReader.h"

#include <QDialog>
#include <QImage>

#include <functional>

class QAudioSink;
class QComboBox;
class QLabel;
class QPushButton;
class QSlider;
class QTimer;

namespace lyra::ui {

class PlayerSource;

class PlayerDialog : public QDialog {
    Q_OBJECT
public:
    explicit PlayerDialog(QWidget *parent = nullptr);
    ~PlayerDialog() override;

    // Where the sessions are, and which one is being recorded right now
    // ("" = none), so that one is left out of the list.
    void setRootProvider(std::function<QString()> fn)      { root_ = std::move(fn); }
    void setRecordingProvider(std::function<QString()> fn) { recordingDir_ = std::move(fn); }
    void setTxActiveProbe(std::function<bool()> fn)        { txActive_ = std::move(fn); }

    void openSession(const QString &dir);   // "" = the newest one
    void refreshList();
    void releaseSession(const QString &dir);   // about to be renamed/deleted
    void stopForTransmit();

    bool   playing() const { return sink_ != nullptr; }
    double positionSec() const;
    void   play();
    void   pause();
    void   seek(double sec);

protected:
    void hideEvent(QHideEvent *e) override;
    void resizeEvent(QResizeEvent *e) override;

private:
    void loadSession(const QString &dir);
    void stopSink();
    void poll();
    void showPosition(double sec);
    void requestPicture(int index);
    void setStatus(const QString &text, bool bad = false);
    void fillDevices();

    std::function<QString()> root_;
    std::function<QString()> recordingDir_;
    std::function<bool()>    txActive_;

    lyra::recorder::SessionReader reader_;
    PlayerSource *source_ = nullptr;
    QAudioSink   *sink_   = nullptr;
    QTimer       *poll_   = nullptr;
    qint64        startFrame_ = 0;     // where the running sink began
    double        restSec_    = 0.0;   // position while paused

    int    wantPic_  = -1;             // picture that should be showing
    int    shownPic_ = -1;
    bool   picBusy_  = false;
    int    picGen_   = 0;              // bumped per session / size change

    QComboBox   *sessions_ = nullptr;
    QLabel      *picture_  = nullptr;
    QLabel      *info_     = nullptr;
    QSlider     *slider_   = nullptr;
    QLabel      *time_     = nullptr;
    QPushButton *playBtn_  = nullptr;
    QPushButton *backBtn_  = nullptr;
    QPushButton *fwdBtn_   = nullptr;
    QSlider     *volume_   = nullptr;
    QComboBox   *device_   = nullptr;
    QLabel      *status_   = nullptr;
};

} // namespace lyra::ui
