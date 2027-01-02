// Lyra — live listening on a KiwiSDR.
//
// Connects, plays the audio on a PC sound device of its own, and passes on
// tuning changes.  Receive only: it never touches Lyra's radio audio or
// transmit path.  It connects openly as Lyra and takes no for an answer.
#pragma once

#include "KiwiAudio.h"
#include "KiwiProtocol.h"

#include <QElapsedTimer>
#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QUrl>

class QAudioSink;
class QIODevice;
class QNetworkAccessManager;
class QNetworkReply;
class QWebSocket;

namespace lyra::kiwi {

class KiwiReceiver : public QObject {
    Q_OBJECT
public:
    enum class State { Off, Connecting, Listening };
    Q_ENUM(State)

    explicit KiwiReceiver(QObject *parent = nullptr);
    ~KiwiReceiver() override;

    void connectTo(const QUrl &page);       // asks /status first
    void openSocket(const QUrl &page);      // straight to the receiver
    void disconnectNow();

    void setTune(const Tune &t);            // rate-limited; newest wins
    void setTransmitting(bool on);
    void setMuteOnTx(bool on);
    void setWanted(bool on);                // listen to it, or keep it quiet
    void setVolume(int percent);
    void setDevice(const QString &description);   // "" = Windows default
    void setUserName(const QString &name) { user_ = name; }

    State   state() const      { return state_; }
    bool    inRange() const    { return inRange_; }
    bool    audible() const    { return sink_ != nullptr; }
    double  dbm() const        { return dbm_; }
    double  speakerLevel() const { return sink_ ? audio_.level() : 0.0; }
    QString stationName() const { return station_; }

signals:
    void stateChanged();
    void rangeChanged();
    void failed(const QString &why);
    void soundFailed(const QString &why);

private:
    void onStatus(QNetworkReply *r);
    void onFrame(const QByteArray &frame);
    void onMessage(const QString &name, const QString &value);
    void startStream();
    void send(const QString &cmd);
    void sendTune();
    void updateSink();
    void stopSink();
    void setState(State s);
    void fail(const QString &why);
    void dropSocket();

    QNetworkAccessManager  *net_ = nullptr;
    QPointer<QNetworkReply> status_;
    QPointer<QWebSocket>    ws_;
    QTimer   keepAlive_, tuneTimer_, resume_;
    QElapsedTimer quiet_;                   // since the last audio block

    State   state_ = State::Off;
    QString station_, user_, device_;
    QString timePassword_;
    Tune    want_, sent_;
    bool    haveWant_ = false;
    bool    streaming_ = false;
    bool    inRange_ = true;
    double  maxKHz_ = 30000.0, offsetKHz_ = 0.0;
    double  dbm_ = -127.0;

    KiwiAudio   audio_;
    QIODevice  *source_ = nullptr;
    QAudioSink *sink_ = nullptr;
    bool wanted_ = true, tx_ = false, muteOnTx_ = true, holdAfterTx_ = false;
};

}  // namespace lyra::kiwi
