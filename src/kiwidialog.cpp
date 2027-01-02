#include "kiwidialog.h"

#include <QAudioDevice>
#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMediaDevices>
#include <QPushButton>
#include <QRadioButton>
#include <QSettings>
#include <QSlider>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>

namespace lyra::ui {

using lyra::kiwi::KiwiReceiver;
using State = KiwiReceiver::State;

KiwiDialog::KiwiDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle(tr("Lyra — Web receiver"));
    setMinimumWidth(460);
    QSettings s;
    auto *outer = new QVBoxLayout(this);

    auto *top = new QHBoxLayout;
    pick_ = new QComboBox;
    pick_->setToolTip(tr("The KiwiSDR receivers you saved in "
                         "Settings → Apps."));
    connect_ = new QPushButton(tr("Connect"));
    connect_->setAutoDefault(false);
    auto *browser = new QPushButton(tr("Open in browser"));
    browser->setAutoDefault(false);
    browser->setToolTip(tr("Shows its own page, with the waterfall."));
    top->addWidget(pick_, 1);
    top->addWidget(connect_);
    top->addWidget(browser);
    outer->addLayout(top);

    station_ = new QLabel;
    station_->setTextFormat(Qt::PlainText);     // comes from the receiver
    station_->setWordWrap(true);
    outer->addWidget(station_);
    live_ = new QLabel;
    QFont f = live_->font();
    f.setPointSizeF(f.pointSizeF() + 3.0);
    f.setBold(true);
    live_->setFont(f);
    outer->addWidget(live_);

    auto *hear = new QHBoxLayout;
    hear->addWidget(new QLabel(tr("Listen to")));
    auto *grp = new QButtonGroup(this);
    const QString names[3] = {tr("My radio"), tr("Web receiver"), tr("Both")};
    for (int i = 0; i < 3; ++i) {
        listen_[i] = new QRadioButton(names[i]);
        grp->addButton(listen_[i], i);
        hear->addWidget(listen_[i]);
    }
    hear->addStretch(1);
    listen_[Remote]->setChecked(true);
    outer->addLayout(hear);

    follow_ = new QCheckBox(tr("Follow Lyra's frequency, mode and filter"));
    follow_->setChecked(s.value(QStringLiteral("kiwi/follow"), true).toBool());
    outer->addWidget(follow_);
    muteTx_ = new QCheckBox(tr("Mute it while I transmit"));
    muteTx_->setChecked(s.value(QStringLiteral("kiwi/muteOnTx"), true).toBool());
    muteTx_->setToolTip(tr("Off = you hear yourself on the web receiver, "
                           "late. Use headphones."));
    outer->addWidget(muteTx_);

    auto *form = new QFormLayout;
    volume_ = new QSlider(Qt::Horizontal);
    volume_->setRange(0, 100);
    volume_->setValue(s.value(QStringLiteral("kiwi/volume"), 60).toInt());
    volume_->setToolTip(tr("The web receiver only. Lyra's own Volume is not "
                           "changed."));
    form->addRow(tr("Volume"), volume_);
    device_ = new QComboBox;
    device_->addItem(tr("Windows default"), QString());
    for (const QAudioDevice &d : QMediaDevices::audioOutputs())
        device_->addItem(d.description(), d.description());
    device_->setCurrentIndex(std::max(0, device_->findData(
        s.value(QStringLiteral("kiwi/device")).toString())));
    form->addRow(tr("Play on"), device_);
    name_ = new QLineEdit(s.value(QStringLiteral("kiwi/name")).toString());
    name_->setPlaceholderText(QStringLiteral("Lyra SDR"));
    name_->setMaxLength(40);
    name_->setToolTip(tr("Shown to the receiver's owner and its listeners. "
                         "Many owners like to see a callsign."));
    form->addRow(tr("Name to show"), name_);
    outer->addLayout(form);

    note_ = new QLabel;
    note_->setTextFormat(Qt::PlainText);
    note_->setWordWrap(true);
    outer->addWidget(note_);
    outer->addStretch(1);

    rx_.setVolume(volume_->value());
    rx_.setMuteOnTx(muteTx_->isChecked());
    rx_.setDevice(device_->currentData().toString());

    connect(connect_, &QPushButton::clicked, this, [this] {
        if (rx_.state() == State::Off) connectPicked();
        else { rx_.disconnectNow(); setNote(tr("Disconnected.")); }
    });
    connect(browser, &QPushButton::clicked, this, [this] {
        const int i = pick_->currentData().toInt();
        if (openBrowser_ && pick_->currentIndex() >= 0 && i < list_.size())
            openBrowser_(list_[i]);
    });
    connect(pick_, &QComboBox::activated, this, [this] {
        if (rx_.state() != State::Off) connectPicked();
    });
    connect(grp, &QButtonGroup::idClicked, this, [this] { applyListen(); });
    connect(follow_, &QCheckBox::toggled, this, [this](bool on) {
        QSettings().setValue(QStringLiteral("kiwi/follow"), on);
        tuneChanged();
    });
    connect(muteTx_, &QCheckBox::toggled, this, [this](bool on) {
        QSettings().setValue(QStringLiteral("kiwi/muteOnTx"), on);
        rx_.setMuteOnTx(on);
    });
    connect(volume_, &QSlider::valueChanged, this, [this](int v) {
        QSettings().setValue(QStringLiteral("kiwi/volume"), v);
        rx_.setVolume(v);
    });
    connect(device_, &QComboBox::activated, this, [this] {
        const QString d = device_->currentData().toString();
        QSettings().setValue(QStringLiteral("kiwi/device"), d);
        rx_.setDevice(d);
        setNote(QString());
        applyListen();
    });
    connect(name_, &QLineEdit::editingFinished, this, [this] {
        QSettings().setValue(QStringLiteral("kiwi/name"),
                             name_->text().trimmed());
    });
    connect(&rx_, &KiwiReceiver::stateChanged, this, [this] {
        if (rx_.state() == State::Listening) {
            setNote(QString());
            applyListen();
        }
        refresh();
    });
    connect(&rx_, &KiwiReceiver::rangeChanged, this, [this] {
        setNote(rx_.inRange() ? QString()
            : tr("This receiver does not cover that frequency. You hear "
                 "your own radio until you tune back."));
        refresh();
    });
    connect(&rx_, &KiwiReceiver::failed, this,
            [this](const QString &why) { setNote(why, true); refresh(); });
    connect(&rx_, &KiwiReceiver::soundFailed, this, [this](const QString &why) {
        listen_[Radio]->setChecked(true);
        setNote(why, true);
        refresh();
    });
    poll_ = new QTimer(this);
    poll_->setInterval(200);
    connect(poll_, &QTimer::timeout, this, &KiwiDialog::refresh);
    // Closed by the X or Esc: hold no listening slot from a hidden window.
    connect(this, &QDialog::finished, this, [this] {
        rx_.disconnectNow();
        setNote(QString());
        refresh();
    });
    refreshList();
    refresh();
}

void KiwiDialog::setTuneProvider(std::function<lyra::kiwi::Tune()> fn) {
    tune_ = std::move(fn);
    if (tune_) rx_.setTune(tune_());
}

void KiwiDialog::refreshList() {
    const int keep = pick_->currentIndex() >= 0 ? pick_->currentData().toInt()
                                                : -1;
    list_ = lyra::WebReceivers::load();
    pick_->clear();
    for (int i = 0; i < list_.size(); ++i)
        if (list_[i].kind == lyra::WebReceiver::Kiwi
            && !lyra::WebReceivers::link(list_[i], 0, QString()).isEmpty())
            pick_->addItem(lyra::WebReceivers::displayName(list_[i]), i);
    if (pick_->count())
        pick_->setCurrentIndex(std::max(0, pick_->findData(keep)));
}

void KiwiDialog::listenTo(const lyra::WebReceiver &r) {
    refreshList();
    for (int i = 0; i < pick_->count(); ++i) {
        const auto &x = list_[pick_->itemData(i).toInt()];
        if (x.address == r.address && x.name == r.name) {
            pick_->setCurrentIndex(i);
            break;
        }
    }
    connectPicked();
}

void KiwiDialog::connectPicked() {
    if (pick_->currentIndex() < 0) {
        setNote(tr("Add a KiwiSDR in Settings → Apps first."), true);
        return;
    }
    const auto &r = list_[pick_->currentData().toInt()];
    rx_.setUserName(name_->text());
    if (tune_) rx_.setTune(tune_());        // start where Lyra is
    if (listen_[Radio]->isChecked()) listen_[Remote]->setChecked(true);
    setNote(QString());
    rx_.connectTo(lyra::WebReceivers::link(r, 0, QString()));
    refresh();
}

void KiwiDialog::tuneChanged() {
    if (tune_ && follow_->isChecked()) rx_.setTune(tune_());
}

void KiwiDialog::applyListen() {
    rx_.setWanted(!listen_[Radio]->isChecked());
    refresh();
}

void KiwiDialog::refresh() {
    const State st = rx_.state();
    if (st == State::Off) poll_->stop();
    else if (!poll_->isActive()) poll_->start();

    connect_->setText(st == State::Off ? tr("Connect") : tr("Disconnect"));
    station_->setText(rx_.stationName());
    station_->setVisible(!rx_.stationName().isEmpty());
    // Its 0 dB reference is dBm at the antenna; S9 = -73.
    const double db = rx_.dbm();
    const QString sig = db >= -73.0
        ? tr("S9+%1").arg(int(db + 73.0))
        : tr("S%1").arg(std::clamp(int((db + 127.0) / 6.0), 0, 9));
    live_->setText(st == State::Off ? tr("Not connected")
        : st == State::Connecting   ? tr("Connecting…")
        : tr("Connected   %1   (%2 dBm)").arg(sig).arg(int(db)));

    // Never leave the operator with silence: the radio is quiet only while
    // the web receiver really can be heard (or is muted for transmit).
    const bool quiet = st == State::Listening && rx_.inRange()
                    && listen_[Remote]->isChecked();
    if (quiet != quietSent_) {
        quietSent_ = quiet;
        emit radioQuiet(quiet);
    }
    emit speakerLevel(rx_.speakerLevel());
}

void KiwiDialog::setNote(const QString &text, bool bad) {
    note_->setText(text);
    note_->setStyleSheet(bad ? QStringLiteral("QLabel{color:#ffb060;}")
                             : QString());
}

}  // namespace lyra::ui
