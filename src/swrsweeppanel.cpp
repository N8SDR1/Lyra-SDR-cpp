#include "swrsweeppanel.h"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QSettings>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>

#include "bands.h"

using lyra::tx::SweepPoint;
using lyra::tx::SwrSweep;

namespace lyra::ui {

namespace {
const QColor kBack(0x0b, 0x16, 0x20), kGrid(0x1d, 0x34, 0x42), kText(0x9f, 0xb6, 0xc4);
const QColor kGrade[3] = {QColor(0x4c, 0xc3, 0x6a), QColor(0xf0, 0xb0, 0x30),
                          QColor(0xf0, 0x55, 0x4c)};
const QColor kBehind(0x8c, 0x96, 0x9e);
constexpr int kMaxSaved = 60;
constexpr int kBandMoveMs = 700;        // relays and filters after a band change

QString skey(const QString &k) { return QStringLiteral("swrSweep/") + k; }
QString mhz(double hz) { return QString::number(hz / 1e6, 'f', 3); }
}  // namespace

QString SwrSweepPanel::Saved::title() const {
    return QStringLiteral("%1  %2  %3 %  %4")
        .arg(band, antenna, QString::number(powerPct),
             when.toString(QStringLiteral("yyyy-MM-dd HH:mm")));
}

std::vector<quint32> SwrSweepPanel::steps(double loHz, double hiHz, int count,
                                          const std::function<bool(double)> &inBand) {
    std::vector<quint32> out;
    if (!inBand || count < 3 || !(hiHz > loHz)) return out;
    auto ok = [&](double hz) {
        const int b = lyra::bandIndexForFreq(int(hz));
        if (b >= 0 && qstrcmp(lyra::amateurBands()[std::size_t(b)].name, "60m") == 0)
            return false;
        return b >= 0 && inBand(hz - 1000.0) && inBand(hz) && inBand(hz + 1000.0);
    };
    // Bring the ends inside first, so the steps are even.
    while (loHz < hiHz && !ok(loHz)) loHz += 1000.0;
    while (hiHz > loHz && !ok(hiHz)) hiHz -= 1000.0;
    if (hiHz - loHz < 2000.0) return out;
    for (int i = 0; i < count; ++i) {
        const quint32 h = quint32(std::llround(loHz + (hiHz - loHz) * i / (count - 1)));
        if (ok(h) && (out.empty() || out.back() != h)) out.push_back(h);
    }
    return out;
}

SwrSweepPanel::SwrSweepPanel(QWidget *parent) : QWidget(parent) {
    setMouseTracking(true);
    setMinimumSize(360, 260);
    controls_ = new QWidget(this);
    auto *v = new QVBoxLayout(controls_);
    v->setContentsMargins(6, 4, 6, 2);
    v->setSpacing(4);
    auto *a = new QHBoxLayout, *b = new QHBoxLayout, *c = new QHBoxLayout;
    v->addLayout(a);
    v->addLayout(b);
    v->addLayout(c);

    band_ = new QComboBox;
    const auto &bands = lyra::amateurBands();
    for (int i = 0; i < int(bands.size()); ++i)
        if (qstrcmp(bands[std::size_t(i)].name, "60m") != 0)
            band_->addItem(QString::fromLatin1(bands[std::size_t(i)].name), i);
    band_->setToolTip(tr("60 m is not in the list: it is channels, not a band to "
                         "sweep across."));
    auto freq = [&](const QString &tip) {
        auto *s = new QDoubleSpinBox;
        s->setDecimals(3);
        s->setRange(1.8, 54.0);
        s->setSingleStep(0.005);
        s->setKeyboardTracking(false);
        s->setToolTip(tip);
        return s;
    };
    from_ = freq(tr("Start of the range, in MHz."));
    to_   = freq(tr("End of the range, in MHz."));
    whole_ = new QToolButton;
    whole_->setText(tr("Whole band"));
    around_ = new QToolButton;
    around_->setText(tr("Around my dial"));
    around_->setToolTip(tr("50 kHz each side of the frequency you are on."));
    a->addWidget(band_);
    a->addWidget(new QLabel(tr("From")));
    a->addWidget(from_);
    a->addWidget(new QLabel(tr("to")));
    a->addWidget(to_);
    a->addWidget(new QLabel(tr("MHz")));
    a->addStretch(1);
    a->addWidget(whole_);
    a->addWidget(around_);

    QSettings s;
    power_ = new QSpinBox;
    power_->setRange(1, 100);
    power_->setSuffix(QStringLiteral(" %"));
    power_->setValue(std::clamp(s.value(skey(QStringLiteral("power")), 10).toInt(), 1, 100));
    power_->setToolTip(tr("Drive for the sweep only. Your Drive and Tune settings "
                          "are not changed, and your Max Drive limit still counts."));
    steps_ = new QComboBox;
    steps_->addItem(tr("Coarse (21)"), 21);
    steps_->addItem(tr("Normal (51)"), 51);
    steps_->addItem(tr("Fine (101)"), 101);
    steps_->setCurrentIndex(std::max(0, steps_->findData(
        s.value(skey(QStringLiteral("steps")), 51).toInt())));
    stopAt_ = new QComboBox;
    for (int x : {3, 4, 5, 8}) stopAt_->addItem(QStringLiteral("%1:1").arg(x), x);
    stopAt_->setCurrentIndex(std::max(0, stopAt_->findData(
        s.value(skey(QStringLiteral("stopAt")), 4).toInt())));
    stopAt_->setToolTip(tr("When the SWR reaches this, it goes no further that way."));
    go_ = new QPushButton(tr("Start sweep"));
    b->addWidget(new QLabel(tr("Power")));
    b->addWidget(power_);
    b->addWidget(new QLabel(tr("Steps")));
    b->addWidget(steps_);
    b->addWidget(new QLabel(tr("Stop at")));
    b->addWidget(stopAt_);
    b->addStretch(1);
    b->addWidget(go_);

    savedBox_ = new QComboBox;
    savedBox_->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    savedBox_->setMinimumContentsLength(22);
    savedBox_->setToolTip(tr("A saved sweep, drawn in gray behind the new one."));
    save_ = new QToolButton;
    save_->setText(tr("Save"));
    save_->setToolTip(tr("Keeps this sweep under its band, antenna and power."));
    del_ = new QToolButton;
    del_->setText(tr("Delete"));
    del_->setToolTip(tr("Deletes the saved sweep chosen here."));
    c->addWidget(new QLabel(tr("Compare with")));
    c->addWidget(savedBox_, 1);
    c->addWidget(save_);
    c->addWidget(del_);

    note_ = new QLabel;
    note_->setWordWrap(true);
    note_->setContentsMargins(8, 0, 8, 4);
    auto *all = new QVBoxLayout(this);
    all->setContentsMargins(0, 0, 0, 0);
    all->addWidget(controls_);
    all->addStretch(1);
    all->addWidget(note_);
    // The space bar keys the radio.
    for (QWidget *w : std::initializer_list<QWidget *>{band_, whole_, around_, steps_,
                                                       stopAt_, go_, savedBox_, save_, del_})
        w->setFocusPolicy(Qt::NoFocus);
    from_->setFocusPolicy(Qt::ClickFocus);
    to_->setFocusPolicy(Qt::ClickFocus);
    power_->setFocusPolicy(Qt::ClickFocus);

    connect(band_, &QComboBox::currentIndexChanged, this, &SwrSweepPanel::pickBand);
    connect(from_, &QDoubleSpinBox::valueChanged, this, &SwrSweepPanel::rangeEdited);
    connect(to_, &QDoubleSpinBox::valueChanged, this, &SwrSweepPanel::rangeEdited);
    connect(whole_, &QToolButton::clicked, this, &SwrSweepPanel::wholeBand);
    connect(around_, &QToolButton::clicked, this, &SwrSweepPanel::aroundDial);
    connect(power_, &QSpinBox::valueChanged, this, [](int p) {
        QSettings().setValue(skey(QStringLiteral("power")), p);
    });
    connect(steps_, &QComboBox::currentIndexChanged, this, [this](int) {
        QSettings().setValue(skey(QStringLiteral("steps")), steps_->currentData());
    });
    connect(stopAt_, &QComboBox::currentIndexChanged, this, [this](int) {
        QSettings().setValue(skey(QStringLiteral("stopAt")), stopAt_->currentData());
    });
    connect(go_, &QPushButton::clicked, this, &SwrSweepPanel::startStop);
    connect(save_, &QToolButton::clicked, this, &SwrSweepPanel::save);
    connect(savedBox_, &QComboBox::currentIndexChanged, this, [this](int) {
        behind_ = savedBox_->currentData().toInt();
        del_->setEnabled(behind_ >= 0);
        update();
    });
    connect(del_, &QToolButton::clicked, this, [this]() {
        if (behind_ < 0 || behind_ >= int(saved_.size())) return;
        saved_.erase(saved_.begin() + behind_);
        behind_ = -1;
        storeSaved();
        fillSavedList();
        update();
    });
    connect(&sweep_, &SwrSweep::progress, this, [this]() {
        shown_ = sweep_.points();
        update();
    });
    connect(&sweep_, &SwrSweep::finished, this, &SwrSweepPanel::done);
    loadSaved();
    fillSavedList();
    refresh();
}

void SwrSweepPanel::setHost(Host h) {
    host_ = std::move(h);
    sweep_.setRadio(host_.radio);
    const int dialBand = host_.dialHz ? lyra::bandIndexForFreq(int(host_.dialHz())) : -1;
    const int row = band_->findData(dialBand);
    band_->setCurrentIndex(std::max(0, row));
    pickBand(band_->currentIndex());
}

void SwrSweepPanel::pickBand(int row) {
    if (row < 0 || !host_.inHamBand) return;
    QSettings s;
    const QString n = band_->currentText();
    const double lo = s.value(skey(n + QStringLiteral("/lo")), 0.0).toDouble();
    const double hi = s.value(skey(n + QStringLiteral("/hi")), 0.0).toDouble();
    if (lo > 0.0 && steps(lo, hi, 21, host_.inHamBand).size() >= 3) setRange(lo, hi, false);
    else                                                            wholeBand();
}

void SwrSweepPanel::setRange(double loHz, double hiHz, bool remember) {
    {
        const QSignalBlocker a(from_), b(to_);
        from_->setValue(loHz / 1e6);
        to_->setValue(hiHz / 1e6);
    }
    if (remember) rangeEdited();
    else          refresh();
    if (!busy()) say(QString());
}

void SwrSweepPanel::rangeEdited() {
    const QString n = band_->currentText();
    QSettings s;
    s.setValue(skey(n + QStringLiteral("/lo")), std::round(from_->value() * 1e6));
    s.setValue(skey(n + QStringLiteral("/hi")), std::round(to_->value() * 1e6));
    refresh();
}

void SwrSweepPanel::wholeBand() {
    const auto &b = lyra::amateurBands()[std::size_t(band_->currentData().toInt())];
    // As far as the band goes where the operator is.
    const auto p = steps(b.low, b.high, 3, host_.inHamBand);
    if (p.size() < 2) { setRange(b.low, b.high, true); return; }
    setRange(p.front() - 1000.0, p.back() + 1000.0, true);
}

void SwrSweepPanel::aroundDial() {
    const double d = host_.dialHz ? double(host_.dialHz()) : 0.0;
    const int row = band_->findData(lyra::bandIndexForFreq(int(d)));
    if (row < 0) {
        say(tr("You are not on a band that can be swept."), true);
        return;
    }
    {
        const QSignalBlocker b(band_);
        band_->setCurrentIndex(row);
    }
    const auto p = steps(d - 50000.0, d + 50000.0, 21, host_.inHamBand);
    if (p.size() < 3) { say(tr("There is no room to sweep here."), true); return; }
    setRange(p.front(), p.back(), true);
}

void SwrSweepPanel::startStop() {
    if (busy()) {
        if (moving_) { moving_ = false; done(tr("Stopped."), false); }
        else         sweep_.stop(tr("Stopped."));
        return;
    }
    if (!host_.dialHz) return;
    const auto &b = lyra::amateurBands()[std::size_t(band_->currentData().toInt())];
    const double lo = std::max(double(b.low), from_->value() * 1e6);
    const double hi = std::min(double(b.high), to_->value() * 1e6);
    plan_ = {};
    plan_.hz = steps(lo, hi, steps_->currentData().toInt(), host_.inHamBand);
    if (plan_.hz.size() < 3) {
        say(tr("That range is not inside %1. Check From and To.")
                .arg(band_->currentText()), true);
        return;
    }
    const QString no = host_.radio.refuse();
    if (!no.isEmpty()) { say(no, true); return; }

    quint32 dial = host_.dialHz();
    const bool inside = dial >= plan_.hz.front() && dial <= plan_.hz.back();
    plan_.startHz = inside ? dial : quint32((quint64(plan_.hz.front()) + plan_.hz.back()) / 2);
    plan_.powerPct = std::clamp(power_->value(), 1,
        std::max(1, host_.maxPowerPct ? host_.maxPowerPct() : 100));
    plan_.stopSwr = stopAt_->currentData().toDouble();
    // Turn back before Lyra's own SWR protection has to cut the transmission.
    const double prot = host_.protectLimit ? host_.protectLimit() : 0.0;
    heldBy_ = 0.0;
    if (prot > 0.0 && prot - 0.3 < plan_.stopSwr) {
        plan_.stopSwr = std::max(1.3, prot - 0.3);
        heldBy_ = prot;
    }

    if (host_.confirm && !host_.confirm(
            tr("This will transmit a carrier from %1 to %2 MHz at %3 % drive.\n\n"
               "Listen first, and stay inside what your license allows. With an "
               "amplifier, put it in standby so you measure the antenna.")
                .arg(mhz(plan_.hz.front()), mhz(plan_.hz.back()))
                .arg(plan_.powerPct)))
        return;
    if (busy()) return;
    dial = host_.dialHz();              // the question may have been open a while

    shownPct_ = plan_.powerPct;
    shownBand_ = band_->currentText();
    shownAntenna_ = host_.antenna ? host_.antenna() : QString();
    viewLo_ = plan_.hz.front();
    viewHi_ = plan_.hz.back();
    shown_.clear();
    returnTo_ = 0;
    if (lyra::bandIndexForFreq(int(dial)) == band_->currentData().toInt()) {
        begin();
        return;
    }
    // Another band: go there first, so its filters are in before we transmit.
    returnTo_ = dial;
    moving_ = true;
    tuning_ = true;
    host_.tune(plan_.startHz);
    tuning_ = false;
    say(tr("Going to %1…").arg(shownBand_));
    refresh();
    emit busyChanged(true);
    QTimer::singleShot(kBandMoveMs, this, [this]() {
        if (!moving_) return;
        moving_ = false;
        begin();
    });
}

void SwrSweepPanel::begin() {
    // The move may have been refused or undone in the meantime.
    if (lyra::bandIndexForFreq(int(host_.dialHz())) != lyra::bandIndexForFreq(int(plan_.startHz))) {
        done(tr("Lyra is not on %1, so nothing was sent.").arg(shownBand_), false);
        return;
    }
    const QString no = sweep_.start(plan_);
    if (!no.isEmpty()) { done(no, false); return; }
    shown_ = sweep_.points();
    say(tr("Transmitting. Press Stop, or your foot switch, to end it."));
    refresh();
    emit busyChanged(true);
}

void SwrSweepPanel::done(const QString &note, bool ok) {
    if (!sweep_.points().empty() && !shown_.empty()) shown_ = sweep_.points();
    if (returnTo_ != 0) {
        const quint32 back = returnTo_;
        returnTo_ = 0;
        // Not under somebody else's transmission.
        if (!host_.radio.wanted()) {
            tuning_ = true;
            host_.tune(back);
            tuning_ = false;
        }
    }
    QString t = note;
    // Only where it made the difference: raising Stop at would not help.
    bool hit = false;
    for (const SweepPoint &p : shown_) hit = hit || p.swr >= plan_.stopSwr;
    if (heldBy_ > 0.0 && hit)
        t += tr("  Your SWR protection is set to %1:1, so the sweep turns back "
                "just under that.").arg(heldBy_, 0, 'f', 1);
    else if (!ok && hit)
        t += tr("  Raise Stop at to plot it anyway.");
    int seen = 0;
    for (const SweepPoint &p : shown_) seen += p.swr > 0.0;
    const int b = SwrSweep::best(shown_);
    if (b >= 0 && seen > 1) {
        t += tr("  Best %1:1 at %2 MHz.").arg(shown_[std::size_t(b)].swr, 0, 'f', 2)
                                          .arg(mhz(shown_[std::size_t(b)].hz));
        for (double lim : {1.5, 2.0}) {
            double lo = 0, hi = 0;
            bool ol = false, oh = false;
            if (SwrSweep::width(shown_, lim, &lo, &hi, &ol, &oh))
                t += tr("  Under %1: %2 to %3 (%4%5 kHz).")
                         .arg(lim, 0, 'f', 1).arg(mhz(lo), mhz(hi),
                              ol || oh ? tr("at least ") : QString())
                         .arg(qRound((hi - lo) / 1000.0));
        }
    }
    say(t, !ok);
    refresh();
    emit busyChanged(false);
}

void SwrSweepPanel::onDialMoved() {
    if (tuning_) return;
    if (moving_) { moving_ = false; returnTo_ = 0; done(tr("Stopped: you tuned the radio."), false); }
    else if (sweep_.running()) { returnTo_ = 0; sweep_.stop(tr("Stopped: you tuned the radio.")); }
    update();
}

void SwrSweepPanel::hideEvent(QHideEvent *e) {
    if (moving_) { moving_ = false; done(tr("Stopped: the window was closed."), false); }
    sweep_.stop(tr("Stopped: the window was closed."));
    QWidget::hideEvent(e);
}

void SwrSweepPanel::showEvent(QShowEvent *e) {
    QWidget::showEvent(e);
    refresh();
}

void SwrSweepPanel::refresh() {
    const bool on = busy();
    go_->setText(on ? tr("Stop") : tr("Start sweep"));
    go_->setStyleSheet(on ? QStringLiteral("QPushButton{background:#b3261e;color:white;"
                                           "font-weight:700;}") : QString());
    for (QWidget *w : std::initializer_list<QWidget *>{band_, from_, to_, whole_, around_,
                                                       steps_, stopAt_, power_})
        w->setEnabled(!on);
    save_->setEnabled(!on && SwrSweep::best(shown_) >= 0);
    del_->setEnabled(behind_ >= 0);
    if (!on && shown_.empty()) {
        viewLo_ = from_->value() * 1e6;
        viewHi_ = to_->value() * 1e6;
    }
    update();
}

void SwrSweepPanel::say(const QString &t, bool bad) {
    note_->setText(t);
    note_->setStyleSheet(bad ? QStringLiteral("color:#f0b030;") : QString());
}

// ── Saved sweeps ────────────────────────────────────────────────────────────

void SwrSweepPanel::save() {
    Saved s;
    s.band = shownBand_;
    s.antenna = shownAntenna_;
    s.when = QDateTime::currentDateTime();
    s.powerPct = shownPct_;
    s.points = shown_;
    const int b = SwrSweep::best(shown_);
    if (b < 0) return;
    s.watts = shown_[std::size_t(b)].watts;
    saved_.insert(saved_.begin(), s);
    if (int(saved_.size()) > kMaxSaved) saved_.resize(kMaxSaved);
    storeSaved();
    behind_ = behind_ >= 0 ? behind_ + 1 : -1;
    fillSavedList();
    say(tr("Saved: %1").arg(s.title()));
}

void SwrSweepPanel::fillSavedList() {
    const QSignalBlocker b(savedBox_);
    savedBox_->clear();
    savedBox_->addItem(tr("Nothing"), -1);
    for (int i = 0; i < int(saved_.size()); ++i)
        savedBox_->addItem(saved_[std::size_t(i)].title(), i);
    if (behind_ >= int(saved_.size())) behind_ = -1;
    savedBox_->setCurrentIndex(savedBox_->findData(behind_));
    del_->setEnabled(behind_ >= 0);
}

void SwrSweepPanel::storeSaved() const {
    QJsonArray all;
    for (const Saved &s : saved_) {
        QJsonArray pts;
        for (const SweepPoint &p : s.points)
            if (p.swr > 0.0)
                pts.append(QJsonArray{double(p.hz), std::round(p.swr * 1000) / 1000,
                                      std::round(p.watts * 100) / 100});
        all.append(QJsonObject{{QStringLiteral("band"), s.band},
                               {QStringLiteral("antenna"), s.antenna},
                               {QStringLiteral("when"), s.when.toString(Qt::ISODate)},
                               {QStringLiteral("power"), s.powerPct},
                               {QStringLiteral("watts"), s.watts},
                               {QStringLiteral("points"), pts}});
    }
    QSettings().setValue(skey(QStringLiteral("saved")),
                         QString::fromUtf8(QJsonDocument(all).toJson(QJsonDocument::Compact)));
}

void SwrSweepPanel::loadSaved() {
    saved_.clear();
    const auto all = QJsonDocument::fromJson(
        QSettings().value(skey(QStringLiteral("saved"))).toString().toUtf8()).array();
    for (const auto &v : all) {
        const QJsonObject o = v.toObject();
        Saved s;
        s.band = o.value(QStringLiteral("band")).toString();
        s.antenna = o.value(QStringLiteral("antenna")).toString();
        s.when = QDateTime::fromString(o.value(QStringLiteral("when")).toString(), Qt::ISODate);
        s.powerPct = o.value(QStringLiteral("power")).toInt();
        s.watts = o.value(QStringLiteral("watts")).toDouble();
        for (const auto &p : o.value(QStringLiteral("points")).toArray()) {
            const QJsonArray a = p.toArray();
            const double hz = a.at(0).toDouble(), swr = a.at(1).toDouble();
            if (hz > 0.0 && swr >= 1.0)
                s.points.push_back({quint32(hz), swr, a.at(2).toDouble()});
        }
        if (!s.points.empty() && int(saved_.size()) < kMaxSaved) saved_.push_back(s);
    }
}

// ── The picture ─────────────────────────────────────────────────────────────

QRect SwrSweepPanel::plotRect() const {
    const int top = controls_->geometry().bottom() + 6;
    const int bottom = note_->geometry().top() - 20;
    return QRect(QPoint(38, top), QPoint(width() - 10, bottom));
}

double SwrSweepPanel::topSwr() const {
    double m = 3.0;
    for (const SweepPoint &p : shown_) m = std::max(m, p.swr);
    if (behind_ >= 0)
        for (const SweepPoint &p : saved_[std::size_t(behind_)].points) m = std::max(m, p.swr);
    return m <= 3.0 ? 3.0 : m <= 5.0 ? 5.0 : 10.0;
}

void SwrSweepPanel::mouseMoveEvent(QMouseEvent *e) {
    mouse_ = e->pos();
    update();
}

void SwrSweepPanel::leaveEvent(QEvent *) {
    mouse_ = QPoint(-1, -1);
    update();
}

void SwrSweepPanel::mousePressEvent(QMouseEvent *e) {
    const QRect g = plotRect();
    if (e->button() != Qt::LeftButton || !g.contains(e->pos()) || busy()
        || SwrSweep::best(shown_) < 0 || !host_.tune || viewHi_ <= viewLo_) {
        QWidget::mousePressEvent(e);
        return;
    }
    const double hz = viewLo_ + (viewHi_ - viewLo_) * (e->pos().x() - g.left()) / g.width();
    host_.tune(quint32(std::llround(hz / 100.0) * 100));
    e->accept();
}

void SwrSweepPanel::paintEvent(QPaintEvent *) {
    const QRect g = plotRect();
    if (g.height() < 30 || g.width() < 60 || viewHi_ <= viewLo_) return;
    QPainter p(this);
    QFont f = font();
    f.setPixelSize(11);
    p.setFont(f);
    p.fillRect(g, kBack);
    const double top = topSwr();
    // Square-root scale: room for the good part without losing the bad.
    auto Y = [&](double s) {
        const double t = std::sqrt((std::clamp(s, 1.0, top) - 1.0) / (top - 1.0));
        return g.bottom() - 2 - t * (g.height() - 6);
    };
    auto X = [&](double hz) {
        return g.left() + (hz - viewLo_) / (viewHi_ - viewLo_) * g.width();
    };
    for (double s : {1.0, 1.5, 2.0, 2.5, 3.0, 5.0, 10.0}) {
        if (s > top) break;
        const int y = int(Y(s));
        const bool mark = s == kGoodTo || s == kBadFrom;
        QColor c = s == kGoodTo ? kGrade[0] : s == kBadFrom ? kGrade[2] : kGrid;
        if (mark) c.setAlpha(120);
        p.setPen(QPen(c, 1, mark ? Qt::DashLine : Qt::SolidLine));
        p.drawLine(g.left(), y, g.right(), y);
        p.setPen(kText);
        p.drawText(QRect(0, y - 8, g.left() - 5, 16), Qt::AlignRight | Qt::AlignVCenter,
                   QString::number(s, 'f', 1));
    }
    const double span = viewHi_ - viewLo_;
    double step = 1000.0;
    for (double t : {1e3, 2e3, 5e3, 1e4, 2e4, 5e4, 1e5, 2e5, 5e5, 1e6})
        if (span / t <= g.width() / 62.0) { step = t; break; }
        else step = t;
    for (double hz = std::ceil(viewLo_ / step) * step; hz <= viewHi_; hz += step) {
        const int x = int(X(hz));
        p.setPen(kGrid);
        p.drawLine(x, g.top(), x, g.bottom());
        p.setPen(kText);
        p.drawText(QRect(x - 40, g.bottom() + 2, 80, 16), Qt::AlignCenter, mhz(hz));
    }

    p.save();
    p.setClipRect(g);
    p.setRenderHint(QPainter::Antialiasing);
    if (behind_ >= 0 && behind_ < int(saved_.size())) {
        QPainterPath path;
        bool on = false;
        for (const SweepPoint &q : saved_[std::size_t(behind_)].points) {
            const QPointF at(X(q.hz), Y(q.swr));
            on ? path.lineTo(at) : path.moveTo(at);
            on = true;
        }
        p.setPen(QPen(kBehind, 1.6));
        p.drawPath(path);
    }
    // The line changes color exactly where it crosses a limit.
    const SweepPoint *was = nullptr;
    for (const SweepPoint &q : shown_) {
        if (q.swr <= 0.0) { was = nullptr; continue; }
        if (was) {
            std::vector<double> cut{0.0};
            for (double lim : {kGoodTo, kBadFrom})
                if ((was->swr - lim) * (q.swr - lim) < 0.0)
                    cut.push_back((lim - was->swr) / (q.swr - was->swr));
            cut.push_back(1.0);
            std::sort(cut.begin(), cut.end());
            auto at = [&](double t) {
                return QPointF(X(was->hz + t * (double(q.hz) - was->hz)),
                               Y(was->swr + t * (q.swr - was->swr)));
            };
            for (std::size_t i = 1; i < cut.size(); ++i) {
                const double mid = (cut[i - 1] + cut[i]) / 2.0;
                p.setPen(QPen(kGrade[grade(was->swr + mid * (q.swr - was->swr))], 2.6,
                              Qt::SolidLine, Qt::RoundCap));
                p.drawLine(at(cut[i - 1]), at(cut[i]));
            }
        } else {
            p.setPen(Qt::NoPen);
            p.setBrush(kGrade[grade(q.swr)]);
            p.drawEllipse(QPointF(X(q.hz), Y(q.swr)), 2.0, 2.0);
        }
        was = &q;
    }
    p.setBrush(Qt::NoBrush);
    if (host_.dialHz) {
        const double d = host_.dialHz();
        if (d >= viewLo_ && d <= viewHi_) {
            p.setPen(QPen(QColor(0xff, 0xa7, 0x26), 1.2));
            p.drawLine(QPointF(X(d), g.top()), QPointF(X(d), g.bottom()));
        }
    }
    const int cur = sweep_.current();
    if (sweep_.running() && cur >= 0) {
        const double x = X(sweep_.points()[std::size_t(cur)].hz);
        p.setPen(QPen(kGrade[2], 1.5));
        p.drawLine(QPointF(x, g.top()), QPointF(x, g.bottom()));
    }
    const int b = SwrSweep::best(shown_);
    if (b >= 0 && !busy()) {
        const SweepPoint &q = shown_[std::size_t(b)];
        const QPointF at(X(q.hz), Y(q.swr));
        p.setPen(QPen(Qt::white, 1.4));
        p.drawEllipse(at, 4.0, 4.0);
    }
    p.restore();

    // What the colors mean, and the power it was measured at.
    int x = g.left() + 6;
    const int ly = g.top() + 13;
    const QString names[3] = {tr("Good, to 1.5"), tr("Marginal"), tr("Bad, 2.5 and up")};
    for (int i = 0; i < 3; ++i) {
        p.setPen(QPen(kGrade[i], 3));
        p.drawLine(x, ly - 4, x + 14, ly - 4);
        p.setPen(kText);
        p.drawText(x + 18, ly, names[i]);
        x += 18 + p.fontMetrics().horizontalAdvance(names[i]) + 14;
    }
    double w = 0.0;
    if (sweep_.running() && host_.radio.fwdW) w = host_.radio.fwdW();
    else if (b >= 0)                          w = shown_[std::size_t(b)].watts;
    if (w > 0.0) {
        p.setPen(kText);
        p.drawText(g.adjusted(0, 18, -6, 0), Qt::AlignRight | Qt::AlignTop,
                   tr("%1 W").arg(w, 0, 'f', w < 10.0 ? 1 : 0));
    }
    if (g.contains(mouse_)) {
        const double hz = viewLo_ + span * (mouse_.x() - g.left()) / g.width();
        const SweepPoint *a = nullptr, *c = nullptr;
        for (const SweepPoint &q : shown_) {
            if (q.swr <= 0.0) continue;
            if (q.hz <= hz) a = &q;
            else { c = &q; break; }
        }
        QString t = tr("%1 MHz").arg(mhz(hz));
        if (a && c)
            t += QStringLiteral("  %1:1").arg(
                a->swr + (c->swr - a->swr) * (hz - a->hz) / (double(c->hz) - a->hz), 0, 'f', 2);
        p.setPen(QPen(kText, 1, Qt::DotLine));
        p.drawLine(mouse_.x(), g.top(), mouse_.x(), g.bottom());
        p.setPen(Qt::white);
        p.drawText(g.adjusted(0, 0, -6, -4), Qt::AlignRight | Qt::AlignBottom, t);
    }
}

}  // namespace lyra::ui
