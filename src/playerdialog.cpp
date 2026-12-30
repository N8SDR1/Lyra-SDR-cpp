// Lyra — Session player.  See playerdialog.h.

#include "playerdialog.h"

#include <QAudioDevice>
#include <QAudioFormat>
#include <QAudioSink>
#include <QCheckBox>
#include <QComboBox>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QImageReader>
#include <QLabel>
#include <QMediaDevices>
#include <QMouseEvent>
#include <QPointer>
#include <QPushButton>
#include <QSettings>
#include <QSignalBlocker>
#include <QSlider>
#include <QStyle>
#include <QStyleOptionSlider>
#include <QThreadPool>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>

#include <algorithm>
#include <vector>

namespace lyra::ui {

using lyra::recorder::SessionReader;

namespace {
constexpr int kFrameBytes = 4;      // 16-bit stereo out
constexpr int kBufferMs   = 400;    // rides out a busy moment in the window
constexpr int kSliderHz   = 10;     // slider steps per second

QString clockText(double sec) {
    const qint64 s = qint64(std::max(0.0, sec));
    const QString ms = QStringLiteral("%1:%2")
        .arg((s / 60) % 60, 2, 10, QLatin1Char('0'))
        .arg(s % 60, 2, 10, QLatin1Char('0'));
    return s >= 3600 ? QStringLiteral("%1:%2").arg(s / 3600).arg(ms) : ms;
}

// A slider that jumps to where it is clicked.
class SeekSlider : public QSlider {
public:
    using QSlider::QSlider;
protected:
    void mousePressEvent(QMouseEvent *e) override {
        if (e->button() != Qt::LeftButton) return;
        setSliderDown(true);
        setValue(valueAt(e->position().x()));
        e->accept();
    }
    void mouseMoveEvent(QMouseEvent *e) override {
        if (isSliderDown()) setValue(valueAt(e->position().x()));
    }
    void mouseReleaseEvent(QMouseEvent *e) override {
        if (e->button() == Qt::LeftButton) setSliderDown(false);
    }
private:
    int valueAt(double x) const {
        QStyleOptionSlider opt;
        initStyleOption(&opt);
        const QRect gr = style()->subControlRect(QStyle::CC_Slider, &opt,
                                                 QStyle::SC_SliderGroove, this);
        const QRect h = style()->subControlRect(QStyle::CC_Slider, &opt,
                                                QStyle::SC_SliderHandle, this);
        return QStyle::sliderValueFromPosition(
            minimum(), maximum(), int(x) - gr.x() - h.width() / 2,
            std::max(1, gr.width() - h.width()));
    }
};
} // namespace

// What the sound device reads from: the session's audio as 16-bit stereo.
class PlayerSource : public QIODevice {
public:
    PlayerSource(SessionReader *r, QObject *parent) : QIODevice(parent), r_(r) {}
    void begin(qint64 frame) {
        if (isOpen()) close();
        frame_ = frame;
        open(QIODevice::ReadOnly | QIODevice::Unbuffered);
    }
    bool   isSequential() const override { return true; }
    bool   atEnd() const override { return frame_ >= r_->totalFrames(); }
    qint64 bytesAvailable() const override {
        return std::max<qint64>(0, r_->totalFrames() - frame_) * kFrameBytes;
    }
protected:
    qint64 readData(char *data, qint64 max) override {
        const int want = int(std::min<qint64>(max / kFrameBytes, 48000));
        if (want <= 0) return 0;
        buf_.resize(size_t(want) * 2);
        const int n = r_->read(frame_, buf_.data(), want);
        if (n == 0) { frame_ = r_->totalFrames(); return 0; }
        auto *out = reinterpret_cast<qint16 *>(data);
        for (int i = 0; i < n * 2; ++i)
            out[i] = qint16(std::clamp(buf_[size_t(i)], -1.0f, 1.0f) * 32767.0f);
        frame_ += n;
        return qint64(n) * kFrameBytes;
    }
    qint64 writeData(const char *, qint64) override { return -1; }
private:
    SessionReader     *r_;
    qint64             frame_ = 0;
    std::vector<float> buf_;
};

PlayerDialog::PlayerDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle(tr("Lyra — Recording player"));
    resize(860, 520);
    source_ = new PlayerSource(&reader_, this);

    auto *outer = new QVBoxLayout(this);

    auto *top = new QHBoxLayout;
    sessions_ = new QComboBox;
    sessions_->setToolTip(tr("Your recordings, newest first."));
    auto *folderBtn = new QPushButton(tr("Open folder"));
    folderBtn->setAutoDefault(false);
    top->addWidget(new QLabel(tr("Recording:")));
    top->addWidget(sessions_, 1);
    top->addWidget(folderBtn);
    outer->addLayout(top);

    picture_ = new QLabel;
    picture_->setAlignment(Qt::AlignCenter);
    picture_->setMinimumSize(360, 160);
    // The pixmap must not drive the window size.
    picture_->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    picture_->setStyleSheet(QStringLiteral(
        "QLabel{background:#05090d;border:1px solid #2a4a5a;color:#8a9aac;}"));
    outer->addWidget(picture_, 1);

    info_ = new QLabel;
    outer->addWidget(info_);

    auto *seekRow = new QHBoxLayout;
    slider_ = new SeekSlider(Qt::Horizontal);
    slider_->setSingleStep(5 * kSliderHz);
    slider_->setPageStep(30 * kSliderHz);
    slider_->setToolTip(tr("Click or drag to jump to any point."));
    time_ = new QLabel;
    seekRow->addWidget(slider_, 1);
    seekRow->addWidget(time_);
    outer->addLayout(seekRow);

    auto *row = new QHBoxLayout;
    backBtn_ = new QPushButton(tr("« 10 s"));
    playBtn_ = new QPushButton(tr("▶ Play"));
    fwdBtn_  = new QPushButton(tr("10 s »"));
    for (QPushButton *b : {backBtn_, fwdBtn_}) b->setAutoDefault(false);
    playBtn_->setDefault(true);
    playBtn_->setMinimumWidth(90);
    volume_ = new QSlider(Qt::Horizontal);
    volume_->setRange(0, 100);
    volume_->setFixedWidth(120);
    volume_->setToolTip(tr("Playback volume only.  Lyra's own Volume is not changed."));
    volume_->setValue(QSettings().value(QStringLiteral("recorder/playVolume"), 80).toInt());
    device_ = new QComboBox;
    device_->setMaximumWidth(260);
    device_->setToolTip(tr("The PC sound device to play on."));
    row->addWidget(backBtn_);
    row->addWidget(playBtn_);
    row->addWidget(fwdBtn_);
    row->addSpacing(16);
    row->addWidget(new QLabel(tr("Volume")));
    row->addWidget(volume_);
    row->addStretch(1);
    row->addWidget(new QLabel(tr("Play on")));
    row->addWidget(device_);
    outer->addLayout(row);

    auto *air = new QHBoxLayout;
    enableTx_ = new QCheckBox(tr("Enable TX"));
    enableTx_->setToolTip(tr("Allows recordings and voice keyer clips to "
                             "transmit. The same switch as in the Voice "
                             "Keyer."));
    sendBtn_ = new QPushButton(tr("Send on air"));
    sendBtn_->setAutoDefault(false);
    sendBtn_->setFocusPolicy(Qt::NoFocus);      // Space must never key it
    sendBtn_->setToolTip(tr("Transmits this recording from here on, so the "
                            "other station hears how it sounds."));
    air->addWidget(enableTx_);
    air->addWidget(sendBtn_);
    hear_ = new QCheckBox(tr("Hear it here while sending"));
    hear_->setToolTip(tr("Plays it on the device under Play on, at the "
                         "Volume above, while it goes out. Your mic is off "
                         "the air meanwhile. With MON TX on as well you hear "
                         "it twice."));
    hear_->setChecked(QSettings().value(
        QStringLiteral("recorder/hearSending"), true).toBool());
    connect(hear_, &QCheckBox::toggled, this, [this](bool on) {
        QSettings().setValue(QStringLiteral("recorder/hearSending"), on);
        hearSending();
    });
    level_ = new QSlider(Qt::Horizontal);
    level_->setRange(-20, 10);
    level_->setFixedWidth(140);
    level_->setToolTip(tr("Transmit level of the recording. Lyra levels each "
                          "one by itself; this trims it, also while sending. "
                          "Watch ALC. Your Mic Gain is not used."));
    levelLbl_ = new QLabel;
    levelLbl_->setMinimumWidth(100);
    air->addSpacing(16);
    air->addWidget(levelLbl_);
    air->addWidget(level_);
    air->addSpacing(16);
    air->addWidget(hear_);
    air->addStretch(1);
    outer->addLayout(air);
    for (QWidget *w : std::initializer_list<QWidget *>{
             enableTx_, sendBtn_, level_, levelLbl_, hear_})
        w->hide();
    connect(level_, &QSlider::valueChanged, this, [this](int v) {
        if (onAir_.setLevelDb) onAir_.setLevelDb(v);
        levelLbl_->setText(tr("TX level %1 dB").arg(v > 0
            ? QStringLiteral("+%1").arg(v) : QString::number(v)));
    });
    connect(sendBtn_, &QPushButton::clicked, this, &PlayerDialog::toggleSend);
    connect(enableTx_, &QCheckBox::toggled, this, [this](bool on) {
        if (onAir_.enable) onAir_.enable(on);
        if (!on) endSend();
        syncOnAir();
    });

    status_ = new QLabel;
    status_->setWordWrap(true);
    outer->addWidget(status_);

    poll_ = new QTimer(this);
    poll_->setInterval(50);
    connect(poll_, &QTimer::timeout, this, &PlayerDialog::poll);

    connect(sessions_, &QComboBox::activated, this, [this](int i) {
        loadSession(sessions_->itemData(i).toString());
    });
    connect(folderBtn, &QPushButton::clicked, this, [this]() {
        const QString d = !reader_.dir().isEmpty() ? reader_.dir()
                          : root_ ? root_() : QString();
        if (!d.isEmpty()) QDesktopServices::openUrl(QUrl::fromLocalFile(d));
    });
    connect(playBtn_, &QPushButton::clicked, this,
            [this]() { if (playing()) pause(); else play(); });
    connect(backBtn_, &QPushButton::clicked, this,
            [this]() { seek(positionSec() - 10.0); });
    connect(fwdBtn_, &QPushButton::clicked, this,
            [this]() { seek(positionSec() + 10.0); });
    // Dragging only previews the picture and time; the sound jumps on release.
    connect(slider_, &QSlider::valueChanged, this, [this](int v) {
        if (slider_->isSliderDown()) showPosition(double(v) / kSliderHz);
        else                         seek(double(v) / kSliderHz);
    });
    connect(slider_, &QSlider::sliderReleased, this,
            [this]() { seek(double(slider_->value()) / kSliderHz); });
    connect(volume_, &QSlider::valueChanged, this, [this](int v) {
        QSettings().setValue(QStringLiteral("recorder/playVolume"), v);
        if (sink_)
            sink_->setVolume(QAudio::convertVolume(v / 100.0,
                QAudio::LogarithmicVolumeScale, QAudio::LinearVolumeScale));
    });
    connect(device_, &QComboBox::activated, this, [this](int i) {
        QSettings().setValue(QStringLiteral("recorder/playDevice"),
                             device_->itemData(i).toString());
        if (sending_)       hearSending();
        else if (playing()) { pause(); play(); }
    });
    fillDevices();
    loadSession(QString());
}

PlayerDialog::~PlayerDialog() { stopSink(); }

void PlayerDialog::fillDevices() {
    const QString want =
        QSettings().value(QStringLiteral("recorder/playDevice")).toString();
    device_->clear();
    device_->addItem(tr("Windows default"), QString());
    for (const QAudioDevice &d : QMediaDevices::audioOutputs())
        device_->addItem(d.description(), d.description());
    device_->setCurrentIndex(std::max(0, device_->findData(want)));
}

void PlayerDialog::refreshList() {
    const QString keep = reader_.dir();
    const QString busy = recordingDir_ ? recordingDir_() : QString();
    sessions_->clear();
    const QString root = root_ ? root_() : QString();
    if (!root.isEmpty()) {
        const auto subs = QDir(root).entryInfoList(
            QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name | QDir::Reversed);
        for (const QFileInfo &s : subs) {
            const QString path = s.absoluteFilePath();
            if (!busy.isEmpty() && QFileInfo(busy) == QFileInfo(path)) continue;
            if (QDir(path).entryList({QStringLiteral("audio_*.wav")}, QDir::Files)
                    .isEmpty())
                continue;
            sessions_->addItem(s.fileName(), path);
        }
    }
    sessions_->setCurrentIndex(sessions_->findData(keep));
    sessions_->setPlaceholderText(sessions_->count() ? tr("Pick a recording")
                                                     : tr("No recordings yet"));
}

void PlayerDialog::openSession(const QString &dir) {
    if (!playing()) fillDevices();
    refreshList();
    QString want = dir.isEmpty() ? QString() : QFileInfo(dir).absoluteFilePath();
    if (want.isEmpty()) {
        if (!reader_.dir().isEmpty() && sessions_->currentIndex() >= 0)
            return;                     // keep the one that is open
        want = sessions_->itemData(0).toString();
    }
    sessions_->setCurrentIndex(sessions_->findData(want));
    loadSession(want);
}

void PlayerDialog::loadSession(const QString &dir) {
    endSend();
    stopSink();
    ++picGen_;
    wantPic_ = shownPic_ = -1;
    restSec_ = 0.0;
    QString err;
    const bool ok = !dir.isEmpty() && reader_.load(dir, &err);
    if (!ok) reader_.clear();
    picture_->setPixmap(QPixmap());
    picture_->setText(ok && reader_.snapshots().isEmpty()
                          ? tr("This recording has no pictures.") : QString());
    {
        const QSignalBlocker b(slider_);
        slider_->setRange(0, int(reader_.durationSec() * kSliderHz));
    }
    for (QWidget *w : std::initializer_list<QWidget *>{
             slider_, playBtn_, backBtn_, fwdBtn_})
        w->setEnabled(ok);
    syncOnAir();
    if (!err.isEmpty()) setStatus(err, true);
    else                setStatus(QString());
    showPosition(0.0);
}

void PlayerDialog::releaseSession(const QString &dir) {
    if (reader_.dir().isEmpty() || QFileInfo(dir) != QFileInfo(reader_.dir()))
        return;
    loadSession(QString());
}

// ---- sending on the air --------------------------------------------------

void PlayerDialog::setOnAir(OnAir a) {
    onAir_ = std::move(a);
    for (QWidget *w : std::initializer_list<QWidget *>{
             enableTx_, sendBtn_, level_, levelLbl_, hear_})
        w->show();
    {
        const QSignalBlocker b(level_);
        level_->setValue(qRound(onAir_.levelDb()));
    }
    emit level_->valueChanged(level_->value());     // writes the label
    syncOnAir();
}

void PlayerDialog::syncOnAir() {
    if (!onAir_.send) return;
    const bool on = onAir_.enabled();
    {
        const QSignalBlocker b(enableTx_);
        enableTx_->setChecked(on);
    }
    sendBtn_->setText(sending_ ? tr("Stop sending") : tr("Send on air"));
    sendBtn_->setStyleSheet(sending_
        ? QStringLiteral("QPushButton{background:#a02020;color:white;}")
        : QString());
    sendBtn_->setEnabled(sending_ || (on && reader_.totalFrames() > 0));
    playBtn_->setEnabled(!sending_ && reader_.totalFrames() > 0);
}

void PlayerDialog::toggleSend() {
    if (sending_) { endSend(tr("Stopped sending.")); return; }
    if (!onAir_.send || reader_.totalFrames() <= 0) return;
    if (reader_.sampleRate() != 48000) {
        setStatus(tr("Only recordings made at 48 kHz can be sent."), true);
        return;
    }
    pause();
    if (restSec_ >= reader_.durationSec() - 0.1) restSec_ = 0.0;
    const double from = restSec_;
    std::vector<float> mono, lr(2 * 48000);
    qint64 at = qint64(from * 48000);
    const qint64 end = std::min(reader_.totalFrames(),
                                at + qint64(onAir_.maxSec) * 48000);
    mono.reserve(size_t(std::max<qint64>(0, end - at)));
    while (at < end) {
        const int n = reader_.read(at, lr.data(),
                                   int(std::min<qint64>(48000, end - at)));
        if (n <= 0) break;
        for (int i = 0; i < n; ++i)
            mono.push_back(0.5f * (lr[size_t(2 * i)] + lr[size_t(2 * i + 1)]));
        at += n;
    }
    const double len = double(mono.size()) / 48000.0;
    const QString why = onAir_.send(std::move(mono));
    if (!why.isEmpty()) { setStatus(why, true); return; }
    sending_ = true;
    sendFrom_ = from;
    sendLen_ = len;
    sendClock_.start();
    poll_->start();
    setStatus(tr("Sending on the air."));
    hearSending();
    syncOnAir();
}

double PlayerDialog::sendPosition() const {
    return std::min(sendFrom_ + std::min(sendLen_, sendClock_.elapsed() / 1000.0),
                    reader_.durationSec());
}

void PlayerDialog::hearSending() {
    if (!sending_) return;
    stopSink();
    if (hear_->isChecked()) {
        restSec_ = sendPosition();
        if (restSec_ < reader_.durationSec() - 0.1) startSink();
    }
    poll_->start();             // stopSink() ended it; the sending needs it
}

void PlayerDialog::endSend(const QString &note) {
    if (!sending_) return;
    sending_ = false;
    if (onAir_.sending()) onAir_.stop();
    stopSink();                 // the local copy too
    restSec_ = sendPosition();
    showPosition(restSec_);
    setStatus(note);
    syncOnAir();
}

void PlayerDialog::stopForTransmit() {
    if (!playing() || sending_) return;     // our own transmission
    pause();
    setStatus(tr("Stopped because you are transmitting.  Press Play to go on."));
}

double PlayerDialog::positionSec() const {
    if (!sink_) return restSec_;
    // Time actually played; the part still waiting in the buffer is not in it.
    const double sec = double(startFrame_) / reader_.sampleRate()
                       + sink_->processedUSecs() / 1e6;
    return std::clamp(sec, double(startFrame_) / reader_.sampleRate(),
                      reader_.durationSec());
}

void PlayerDialog::play() {
    if (sending_) return;
    if (playing() || reader_.totalFrames() <= 0) return;
    if (txActive_ && txActive_()) {
        setStatus(tr("Can't play while you are transmitting."), true);
        return;
    }
    if (restSec_ >= reader_.durationSec() - 0.1) restSec_ = 0.0;
    if (!startSink()) return;
    playBtn_->setText(tr("❚❚ Pause"));
    setStatus(tr("The radio keeps playing as well; use Mute if you want only "
                 "the recording."));
    poll_->start();
}

bool PlayerDialog::startSink() {
    QAudioDevice dev = QMediaDevices::defaultAudioOutput();
    const QString want = device_->currentData().toString();
    if (!want.isEmpty()) {
        bool found = false;
        for (const QAudioDevice &d : QMediaDevices::audioOutputs())
            if (d.description() == want) { dev = d; found = true; break; }
        if (!found) {
            setStatus(tr("%1 is not connected.  Pick another device.").arg(want), true);
            return false;
        }
    }
    if (dev.isNull()) {
        setStatus(tr("No PC sound device was found."), true);
        return false;
    }
    QAudioFormat fmt;
    fmt.setSampleRate(reader_.sampleRate());
    fmt.setChannelCount(2);
    fmt.setSampleFormat(QAudioFormat::Int16);

    startFrame_ = qint64(restSec_ * reader_.sampleRate());
    source_->begin(startFrame_);
    sink_ = new QAudioSink(dev, fmt, this);
    sink_->setBufferSize(qsizetype(reader_.sampleRate()) * kFrameBytes * kBufferMs / 1000);
    sink_->setVolume(QAudio::convertVolume(volume_->value() / 100.0,
        QAudio::LogarithmicVolumeScale, QAudio::LinearVolumeScale));
    sink_->start(source_);
    if (sink_->error() != QAudio::NoError) {
        stopSink();
        setStatus(tr("Couldn't open %1.  Another program may be using it on its own.")
                      .arg(dev.description()), true);
        return false;
    }
    return true;
}

void PlayerDialog::pause() {
    if (!sink_) return;
    restSec_ = positionSec();
    stopSink();
    showPosition(restSec_);
}

void PlayerDialog::stopSink() {
    poll_->stop();
    if (sink_) {
        QAudioSink *s = sink_;
        sink_ = nullptr;
        s->reset();                     // stops at once, drops the buffer
        s->deleteLater();
    }
    if (source_->isOpen()) source_->close();
    reader_.closeFiles();
    playBtn_->setText(tr("▶ Play"));
}

void PlayerDialog::seek(double sec) {
    if (sending_) return;       // the piece on the air is fixed
    const bool was = playing();
    stopSink();
    restSec_ = std::clamp(sec, 0.0, reader_.durationSec());
    showPosition(restSec_);
    if (was && restSec_ < reader_.durationSec() - 0.1) play();
}

void PlayerDialog::poll() {
    if (sending_) {
        if (!onAir_.sending()) {
            endSend(sendClock_.elapsed() / 1000.0 < sendLen_ - 0.5
                        ? tr("It stopped early: the transmission ended.")
                        : tr("Sent."));
            return;
        }
        if (!slider_->isSliderDown())
            showPosition(sendPosition());
        return;
    }
    if (!sink_) return;
    if (sink_->state() == QAudio::StoppedState) {     // device pulled or failed
        restSec_ = std::max(restSec_, positionSec());
        stopSink();
        setStatus(tr("The sound device stopped.  Pick a device and press Play."), true);
        return;
    }
    if (sink_->state() == QAudio::IdleState && source_->atEnd()) {
        stopSink();
        restSec_ = reader_.durationSec();
        showPosition(restSec_);
        setStatus(QString());
        return;
    }
    if (!slider_->isSliderDown()) showPosition(positionSec());
}

void PlayerDialog::showPosition(double sec) {
    if (!slider_->isSliderDown()) {
        const QSignalBlocker b(slider_);
        slider_->setValue(int(sec * kSliderHz));
    }
    time_->setText(QStringLiteral("%1 / %2").arg(clockText(sec),
                                                 clockText(reader_.durationSec())));
    const int i = reader_.snapshotAt(sec);
    if (i < 0) { info_->clear(); return; }
    const SessionReader::Snapshot &s = reader_.snapshots().at(i);
    QString t = tr("Picture %1 of %2").arg(i + 1).arg(reader_.snapshots().size());
    if (s.freqHz > 0)
        t += QStringLiteral("  ·  %1 MHz %2")
                 .arg(s.freqHz / 1e6, 0, 'f', 4).arg(s.mode);
    if (info_->text() != t) info_->setText(t);
    requestPicture(i);
}

// Decoding a full panadapter PNG takes tens of milliseconds, enough to hitch
// the live display, so it runs on a pool thread, one at a time.
void PlayerDialog::requestPicture(int index) {
    wantPic_ = index;
    if (picBusy_ || index == shownPic_) return;
    picBusy_ = true;
    const QString path = reader_.snapshots().at(index).path;
    const qreal dpr = devicePixelRatioF();
    const QSize box = (QSizeF(picture_->contentsRect().size()) * dpr).toSize();
    const int gen = picGen_;
    QPointer<PlayerDialog> self(this);
    QThreadPool::globalInstance()->start([self, path, box, dpr, gen, index]() {
        QImage img = QImageReader(path).read();
        if (!img.isNull() && !box.isEmpty())
            img = img.scaled(box, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        QMetaObject::invokeMethod(qApp, [self, img, dpr, gen, index]() mutable {
            if (!self) return;
            self->picBusy_ = false;
            if (gen == self->picGen_) {
                self->shownPic_ = index;
                if (img.isNull()) {
                    self->picture_->setPixmap(QPixmap());
                    self->picture_->setText(tr("This picture can't be read."));
                } else {
                    img.setDevicePixelRatio(dpr);
                    self->picture_->setPixmap(QPixmap::fromImage(img));
                }
            }
            const int w = self->wantPic_;
            if (w >= 0 && w < self->reader_.snapshots().size())
                self->requestPicture(w);
        });
    });
}

void PlayerDialog::setStatus(const QString &text, bool bad) {
    status_->setStyleSheet(bad ? QStringLiteral("QLabel{color:#e67878;}")
                               : QStringLiteral("QLabel{color:#8fa6ba;}"));
    status_->setText(text);
}

void PlayerDialog::hideEvent(QHideEvent *e) {
    endSend();
    pause();
    QDialog::hideEvent(e);
}

void PlayerDialog::resizeEvent(QResizeEvent *e) {
    QDialog::resizeEvent(e);
    ++picGen_;                          // redraw the picture at the new size
    shownPic_ = -1;
    if (wantPic_ >= 0 && wantPic_ < reader_.snapshots().size())
        requestPicture(wantPic_);
}

} // namespace lyra::ui
