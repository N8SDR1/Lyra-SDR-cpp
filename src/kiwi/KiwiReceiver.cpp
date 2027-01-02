#include "KiwiReceiver.h"

#include <QAudioDevice>
#include <QAudioFormat>
#include <QAudioSink>
#include <QDateTime>
#include <QHostAddress>
#include <QMediaDevices>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrlQuery>
#include <QWebSocket>

#include <algorithm>
#include <cmath>

namespace lyra::kiwi {

namespace {
constexpr int kFrameBytes   = 4;        // 16-bit stereo
constexpr int kSinkMs       = 200;
constexpr int kTuneEveryMs  = 80;       // while the dial is moving
constexpr int kSilentMs     = 12000;    // no audio for this long = lost
// The receiver is a second or so behind: wait, so the end of your own over
// does not come back.
constexpr int kAfterTxMs    = 700;

class Source : public QIODevice {
public:
    Source(KiwiAudio *a, QObject *parent) : QIODevice(parent), a_(a) {}
    bool   isSequential() const override { return true; }
    qint64 bytesAvailable() const override { return 1 << 16; }
protected:
    qint64 readData(char *d, qint64 max) override {
        const int n = int(std::min<qint64>(max / kFrameBytes, 9600));
        a_->pull(reinterpret_cast<std::int16_t *>(d), n);
        return qint64(n) * kFrameBytes;
    }
    qint64 writeData(const char *, qint64) override { return -1; }
private:
    KiwiAudio *a_;
};

QByteArray agent() { return QByteArrayLiteral("Lyra SDR"); }
}  // namespace

KiwiReceiver::KiwiReceiver(QObject *parent) : QObject(parent) {
    net_ = new QNetworkAccessManager(this);
    source_ = new Source(&audio_, this);
    source_->open(QIODevice::ReadOnly | QIODevice::Unbuffered);

    keepAlive_.setInterval(1000);
    connect(&keepAlive_, &QTimer::timeout, this, [this] {
        if (quiet_.elapsed() > kSilentMs) {
            fail(state_ == State::Listening
                     ? tr("It stopped sending audio.")
                     : tr("It did not start sending audio."));
            return;
        }
        if (streaming_) send(QStringLiteral("SET keepalive"));
        if (sink_ && sink_->state() == QAudio::StoppedState) {
            stopSink();                 // device unplugged or failed
            wanted_ = false;
            emit soundFailed(tr("The sound device stopped. Pick a device "
                                "and listen again."));
        }
    });
    tuneTimer_.setSingleShot(true);
    connect(&tuneTimer_, &QTimer::timeout, this, &KiwiReceiver::sendTune);
    resume_.setSingleShot(true);
    connect(&resume_, &QTimer::timeout, this, [this] {
        holdAfterTx_ = false;
        updateSink();
    });
}

KiwiReceiver::~KiwiReceiver() {
    stopSink();
    dropSocket();
}

void KiwiReceiver::setState(State s) {
    if (s == state_) return;
    state_ = s;
    updateSink();
    emit stateChanged();
}

void KiwiReceiver::fail(const QString &why) {
    disconnectNow();
    emit failed(why);
}

void KiwiReceiver::dropSocket() {
    keepAlive_.stop();
    tuneTimer_.stop();
    streaming_ = false;
    if (status_) {
        status_->disconnect(this);
        status_->abort();
        status_->deleteLater();
        status_.clear();
    }
    if (ws_) {
        ws_->disconnect(this);
        ws_->close(QWebSocketProtocol::CloseCodeGoingAway);
        ws_->deleteLater();
        ws_.clear();
    }
}

void KiwiReceiver::disconnectNow() {
    dropSocket();
    setState(State::Off);
}

// ---- connecting ----------------------------------------------------------

void KiwiReceiver::connectTo(const QUrl &page) {
    disconnectNow();
    station_.clear();
    if (page.host().isEmpty()) {
        emit failed(tr("That is not a web address."));
        return;
    }
    // Asking first costs the receiver nothing; a refused connection would
    // hold one of its slots for a while.
    QUrl u = page;
    u.setPath(QStringLiteral("/status"));
    u.setQuery(QString());
    u.setFragment(QString());
    QNetworkRequest rq(u);
    rq.setHeader(QNetworkRequest::UserAgentHeader, agent());
    rq.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                    QNetworkRequest::NoLessSafeRedirectPolicy);
    rq.setTransferTimeout(8000);
    QNetworkReply *r = net_->get(rq);
    status_ = r;
    r->setProperty("page", page);
    connect(r, &QNetworkReply::finished, this, [this, r] { onStatus(r); });
    setState(State::Connecting);
}

void KiwiReceiver::onStatus(QNetworkReply *r) {
    status_.clear();
    r->deleteLater();
    if (r->error() != QNetworkReply::NoError) {
        fail(tr("No answer from it (%1).").arg(r->errorString()));
        return;
    }
    const auto st = parseStatus(r->read(16384));
    if (!st.contains(QStringLiteral("users_max"))
        && !st.contains(QStringLiteral("sw_version"))) {
        fail(tr("That address does not answer like a KiwiSDR. Open it in "
                "the browser instead."));
        return;
    }
    station_ = st.value(QStringLiteral("name"));
    if (st.value(QStringLiteral("offline")) == QLatin1String("yes")) {
        fail(tr("The owner has taken it offline."));
        return;
    }
    // The owner's setting for other programs.  Not applied on a home network.
    QUrl page = r->property("page").toUrl();
    const QHostAddress ip(page.host());
    const bool local = !ip.isNull() && (ip.isPrivateUse() || ip.isLoopback());
    bool isNum = false;
    const int ext = st.value(QStringLiteral("ext_api")).toInt(&isNum);
    if (isNum && ext <= 0 && !local) {
        fail(tr("Its owner does not allow other programs just now. Open it "
                "in the browser instead."));
        return;
    }
    // Follow a redirect the proxy service may have used.
    page.setScheme(r->url().scheme());
    page.setHost(r->url().host());
    page.setPort(r->url().port());
    openSocket(page);
}

void KiwiReceiver::openSocket(const QUrl &page) {
    dropSocket();
    maxKHz_ = 30000.0;
    offsetKHz_ = 0.0;
    dbm_ = -127.0;
    sent_ = Tune{};
    const QUrlQuery q(page);
    timePassword_ = q.queryItemValue(QStringLiteral("pwd"),
                                     QUrl::FullyEncoded);
    if (timePassword_.isEmpty())
        timePassword_ = q.queryItemValue(QStringLiteral("password"),
                                         QUrl::FullyEncoded);

    QUrl u;
    u.setScheme(page.scheme() == QLatin1String("https")
                    ? QStringLiteral("wss") : QStringLiteral("ws"));
    u.setHost(page.host());
    u.setPort(page.port());
    u.setPath(QStringLiteral("/%1/SND")
                  .arg(QDateTime::currentSecsSinceEpoch()));

    ws_ = new QWebSocket(QString(), QWebSocketProtocol::VersionLatest, this);
    connect(ws_, &QWebSocket::connected, this, [this] {
        send(timePassword_.isEmpty()
                 ? QStringLiteral("SET auth t=kiwi p=")
                 : QStringLiteral("SET auth t=kiwi p=# ipl=%1")
                       .arg(timePassword_));
    });
    connect(ws_, &QWebSocket::binaryMessageReceived, this,
            &KiwiReceiver::onFrame);
    connect(ws_, &QWebSocket::textMessageReceived, this,
            [this](const QString &s) { onFrame(s.toUtf8()); });
    connect(ws_, &QWebSocket::disconnected, this, [this] {
        if (!ws_) return;
        fail(state_ == State::Listening
                 ? tr("The connection was closed.")
                 : tr("It closed the connection without a reason."));
    });
    connect(ws_, &QWebSocket::errorOccurred, this,
            [this](QAbstractSocket::SocketError) {
        if (ws_) fail(tr("Connection problem (%1).").arg(ws_->errorString()));
    });
    QNetworkRequest rq(u);
    rq.setHeader(QNetworkRequest::UserAgentHeader, agent());
    ws_->open(rq);
    quiet_.start();
    keepAlive_.start();
    setState(State::Connecting);
}

void KiwiReceiver::send(const QString &cmd) {
    if (ws_ && ws_->state() == QAbstractSocket::ConnectedState)
        ws_->sendTextMessage(cmd);
}

// ---- messages and audio --------------------------------------------------

void KiwiReceiver::onFrame(const QByteArray &frame) {
    if (frame.startsWith("MSG")) {
        for (const auto &m : parseMessages(frame)) {
            onMessage(m.first, m.second);
            if (!ws_) return;           // refused
        }
        return;
    }
    if (!frame.startsWith("SND")) return;
    const Audio a = parseAudio(frame);
    if (!a.ok || a.samples.empty()) return;
    quiet_.restart();
    dbm_ = a.dbm;
    if (sink_) audio_.push(a.samples.data(), int(a.samples.size()));
    if (state_ != State::Listening) setState(State::Listening);
}

void KiwiReceiver::onMessage(const QString &name, const QString &value) {
    const QString no = refusal(name, value);
    if (!no.isEmpty()) {
        fail(no);
        return;
    }
    if (name == QLatin1String("audio_rate")) {
        send(QStringLiteral("SET AR OK in=%1 out=48000").arg(value.toInt()));
    } else if (name == QLatin1String("sample_rate")) {
        audio_.setInputRate(value.toDouble());
        startStream();
    } else if (name == QLatin1String("bandwidth")) {
        const double khz = value.toDouble() / 1000.0;
        if (khz > 1000.0) maxKHz_ = khz;
    } else if (name == QLatin1String("freq_offset")) {
        offsetKHz_ = value.toDouble();
        sent_ = Tune{};
        if (streaming_) sendTune();
    }
}

void KiwiReceiver::startStream() {
    QString who = user_.simplified().left(40);
    if (who.isEmpty()) who = QStringLiteral("Lyra SDR");
    send(QStringLiteral("SET squelch=0 max=0"));
    send(QStringLiteral("SET ident_user=%1")
             .arg(QString::fromLatin1(QUrl::toPercentEncoding(who))));
    streaming_ = true;
    if (!haveWant_) {
        want_ = tuneFor(5000000, QStringLiteral("AM"), -3000, 3000, 0);
        haveWant_ = true;
    }
    sendTune();
    send(QStringLiteral("SET agc=1 hang=0 thresh=-100 slope=6 decay=1000 "
                        "manGain=50"));
    send(QStringLiteral("SET compression=0"));
    send(QStringLiteral("SET keepalive"));
}

// ---- tuning --------------------------------------------------------------

void KiwiReceiver::setTune(const Tune &t) {
    if (haveWant_ && t == want_) return;
    want_ = t;
    haveWant_ = true;
    if (streaming_ && !tuneTimer_.isActive()) {
        sendTune();
        tuneTimer_.start(kTuneEveryMs);     // catches whatever comes next
    }
}

void KiwiReceiver::sendTune() {
    if (!streaming_ || !haveWant_) return;
    const double khz = want_.hz / 1000.0 - offsetKHz_;
    const bool in = khz >= 0.0 && khz <= maxKHz_;
    if (in && !(want_ == sent_)) {
        send(tuneCommand(want_, offsetKHz_));
        sent_ = want_;
        if (!tuneTimer_.isActive()) tuneTimer_.start(kTuneEveryMs);
    }
    if (in != inRange_) {
        inRange_ = in;
        updateSink();
        emit rangeChanged();
    }
}

// ---- sound ---------------------------------------------------------------

void KiwiReceiver::setTransmitting(bool on) {
    if (on == tx_) return;
    tx_ = on;
    if (on) {
        resume_.stop();
        holdAfterTx_ = true;
    } else {
        resume_.start(kAfterTxMs);
    }
    updateSink();
}

void KiwiReceiver::setMuteOnTx(bool on) { muteOnTx_ = on; updateSink(); }
void KiwiReceiver::setWanted(bool on)   { wanted_ = on;   updateSink(); }

void KiwiReceiver::setVolume(int percent) {
    audio_.setGain(QAudio::convertVolume(std::clamp(percent, 0, 100) / 100.0,
        QAudio::LogarithmicVolumeScale, QAudio::LinearVolumeScale));
}

void KiwiReceiver::setDevice(const QString &description) {
    if (description == device_) return;
    device_ = description;
    stopSink();
    updateSink();
}

void KiwiReceiver::stopSink() {
    if (!sink_) return;
    QAudioSink *s = sink_;
    sink_ = nullptr;
    s->disconnect(this);
    s->reset();                 // drop what is still queued, at once
    s->deleteLater();
    audio_.clear();
}

void KiwiReceiver::updateSink() {
    const bool on = state_ == State::Listening && wanted_ && inRange_
                 && !(muteOnTx_ && (tx_ || holdAfterTx_));
    if (!on) {
        stopSink();
        return;
    }
    if (sink_) return;
    QAudioDevice dev = QMediaDevices::defaultAudioOutput();
    if (!device_.isEmpty()) {
        bool found = false;
        for (const QAudioDevice &d : QMediaDevices::audioOutputs())
            if (d.description() == device_) { dev = d; found = true; break; }
        if (!found) {
            wanted_ = false;
            emit soundFailed(tr("%1 is not connected. Pick another device.")
                                 .arg(device_));
            return;
        }
    }
    QAudioFormat fmt;
    fmt.setSampleRate(KiwiAudio::kOutRate);
    fmt.setChannelCount(2);
    fmt.setSampleFormat(QAudioFormat::Int16);
    audio_.clear();
    sink_ = new QAudioSink(dev, fmt, this);
    sink_->setBufferSize(qsizetype(KiwiAudio::kOutRate) * kFrameBytes
                         * kSinkMs / 1000);
    sink_->start(source_);
    if (sink_->error() != QAudio::NoError) {
        stopSink();
        wanted_ = false;
        emit soundFailed(tr("Couldn't open the sound device."));
    }
}

}  // namespace lyra::kiwi
