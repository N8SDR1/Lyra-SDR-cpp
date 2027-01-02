#include "powercurvebox.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>

#include "bands.h"

namespace lyra::ui {

using lyra::tx::PowerPoint;
using lyra::tx::PowerRun;
using lyra::tx::wattsAt;

namespace {
QString bandName(int b) { return QString::fromUtf8(lyra::paPowerBandName(b)); }
QString watts(double w) { return QString::number(w, 'f', w < 9.95 ? 1 : w < 99.5 ? 1 : 0); }
}

class CurveView : public QWidget {
public:
    explicit CurveView(QWidget *p) : QWidget(p) {
        setMouseTracking(true);
        setMinimumHeight(190);
    }
    struct Mark { QString name; int raw; QColor color; };
    std::vector<double>     line;           // watts at drive 0..255
    std::vector<PowerPoint> dots;           // watts after the trim
    std::vector<Mark>       marks;
    QString                 empty;

protected:
    void mouseMoveEvent(QMouseEvent *e) override { at_ = int(e->position().x()); update(); }
    void leaveEvent(QEvent *) override { at_ = -1; update(); }
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.fillRect(rect(), QColor(0x0b, 0x16, 0x20));
        const QColor grid(0x1d, 0x34, 0x42), text(0x9f, 0xb6, 0xc4);
        const QRectF r = QRectF(rect()).adjusted(52, 12, -24, -24);
        double top = 0.0;
        for (double w : line) top = std::max(top, w);
        for (const PowerPoint &d : dots) top = std::max(top, d.watts);
        if (top <= 0.0) {
            p.setPen(text);
            p.drawText(rect().adjusted(12, 12, -12, -12), Qt::AlignCenter | Qt::TextWordWrap, empty);
            return;
        }
        double step = std::pow(10.0, std::floor(std::log10(top / 4.0)));
        for (double k : {2.0, 2.5, 2.0}) if (top / step > 6.0) step *= k;
        top = std::ceil(top / step - 1e-6) * step;
        const auto x = [&](double raw) { return r.left() + r.width() * raw / 255.0; };
        const auto y = [&](double w) { return r.bottom() - r.height() * w / top; };
        for (double w = 0.0; w <= top + step * 0.01; w += step) {
            p.setPen(grid);
            p.drawLine(QPointF(r.left(), y(w)), QPointF(r.right(), y(w)));
            p.setPen(text);
            p.drawText(QRectF(0, y(w) - 8, 46, 16), Qt::AlignRight | Qt::AlignVCenter,
                       tr("%1 W").arg(w, 0, 'g', 4));
        }
        for (int pct = 0; pct <= 100; pct += 20) {
            p.setPen(grid);
            p.drawLine(QPointF(x(pct * 2.55), r.top()), QPointF(x(pct * 2.55), r.bottom()));
            p.setPen(text);
            p.drawText(QRectF(x(pct * 2.55) - 24, r.bottom() + 4, 48, 16), Qt::AlignCenter,
                       QStringLiteral("%1 %").arg(pct));
        }
        for (const Mark &m : marks) {
            p.setPen(QPen(m.color, 1, Qt::DashLine));
            p.drawLine(QPointF(x(m.raw), r.top()), QPointF(x(m.raw), r.bottom()));
        }
        const QColor cy(0, 229, 255);
        if (!line.empty()) {
            QPainterPath path(QPointF(x(0), y(0)));
            for (std::size_t i = 1; i < line.size(); ++i) path.lineTo(x(double(i)), y(line[i]));
            p.setPen(QPen(cy, 1.8));
            p.drawPath(path);
        }
        p.setPen(Qt::NoPen);
        p.setBrush(cy);
        for (const PowerPoint &d : dots) p.drawEllipse(QPointF(x(d.raw), y(d.watts)), 2.5, 2.5);
        if (at_ >= r.left() && at_ <= r.right() && !line.empty()) {
            const int raw = std::clamp(int(std::lround((at_ - r.left()) / r.width() * 255.0)), 0, 255);
            const QString t = tr("%1 % = %2 W").arg(raw / 2.55, 0, 'f', 0).arg(watts(line[std::size_t(raw)]));
            p.setBrush(Qt::NoBrush);
            p.setPen(QPen(QColor(255, 200, 90), 1));
            p.drawEllipse(QPointF(x(raw), y(line[std::size_t(raw)])), 5, 5);
            const double w = p.fontMetrics().horizontalAdvance(t) + 12;
            QRectF b(std::min(x(raw) + 10, r.right() - w), r.bottom() - 26, w, 18);
            p.fillRect(b, QColor(10, 14, 20, 230));
            p.drawText(b, Qt::AlignCenter, t);
        }
    }
private:
    int at_ = -1;
};

PowerCurveBox::PowerCurveBox(QWidget *parent) : QWidget(parent) {
    auto *v = new QVBoxLayout(this);
    v->setContentsMargins(0, 0, 0, 0);
    auto *row = new QHBoxLayout;
    go_ = new QPushButton(this);
    band_ = new QComboBox(this);
    for (int b : lyra::paPowerBandDisplayOrder()) band_->addItem(bandName(b), b);
    clear_ = new QPushButton(tr("Clear"), this);
    clear_->setToolTip(tr("Forgets the curve of the band shown."));
    row->addWidget(go_);
    row->addSpacing(16);
    row->addWidget(new QLabel(tr("Show"), this));
    row->addWidget(band_);
    row->addWidget(clear_);
    row->addStretch(1);
    v->addLayout(row);
    note_ = new QLabel(this);
    note_->setWordWrap(true);
    note_->hide();
    v->addWidget(note_);
    view_ = new CurveView(this);
    v->addWidget(view_);
    info_ = new QLabel(this);
    info_->setWordWrap(true);
    v->addWidget(info_);

    auto *show = new QHBoxLayout;
    inWatts_ = new QCheckBox(tr("Show the Drive and Tune sliders in watts"), this);
    inWatts_->setToolTip(tr("On every band that is measured.  Other bands stay in "
                            "percent.  Your settings and your power do not change."));
    top_ = new QDoubleSpinBox(this);
    top_->setRange(0.0, 1500.0);
    top_->setDecimals(0);
    top_->setSuffix(tr(" W"));
    top_->setSpecialValueText(tr("Full power"));
    top_->setKeyboardTracking(false);
    top_->setToolTip(tr("Where the sliders end.  0 = the band's full power.  It only "
                        "sets the scale; it does not protect an amplifier."));
    show->addWidget(inWatts_);
    show->addSpacing(16);
    show->addWidget(new QLabel(tr("Sliders go up to"), this));
    show->addWidget(top_);
    show->addStretch(1);
    v->addLayout(show);
    connect(inWatts_, &QCheckBox::toggled, this, [this](bool on) {
        if (host_.setInWatts) host_.setInWatts(on);
        refresh();
    });
    connect(top_, &QDoubleSpinBox::valueChanged, this, [this](double w) {
        if (host_.setTop) host_.setTop(w);
    });

    connect(go_, &QPushButton::clicked, this, &PowerCurveBox::startStop);
    connect(band_, &QComboBox::currentIndexChanged, this, &PowerCurveBox::refresh);
    connect(clear_, &QPushButton::clicked, this, [this]() {
        if (host_.save) host_.save(band_->currentData().toInt(), {});
        refresh();
    });
    connect(&run_, &PowerRun::progress, this, [this]() {
        say(tr("Transmitting on %1: step %2 of %3. Press Stop or your foot switch to end it.")
                .arg(bandName(runBand_))
                .arg(std::min(int(run_.points().size()) + 1, run_.stepCount()))
                .arg(run_.stepCount()));
        refresh();
    });
    connect(&run_, &PowerRun::finished, this, &PowerCurveBox::done);
    auto *t = new QTimer(this);             // the Drive and Tune marks follow
    t->setInterval(500);
    connect(t, &QTimer::timeout, this, [this]() { if (isVisible()) refresh(); });
    t->start();
    refresh();
}

void PowerCurveBox::setHost(Host h) {
    host_ = std::move(h);
    run_.setRadio(host_.radio);
    if (host_.inWatts) {
        const QSignalBlocker a(inWatts_), b(top_);
        inWatts_->setChecked(host_.inWatts());
        top_->setValue(host_.top());
    }
    refresh();
}

void PowerCurveBox::say(const QString &t, bool bad) {
    note_->setText(t);
    note_->setStyleSheet(bad ? QStringLiteral("color:#f2b749;") : QString());
    note_->setVisible(!t.isEmpty());
}

void PowerCurveBox::onDialMoved() {
    run_.stop(tr("Stopped: you tuned or changed the mode."));
}

void PowerCurveBox::hideEvent(QHideEvent *e) {
    run_.stop(tr("Stopped."));
    QWidget::hideEvent(e);
}

void PowerCurveBox::showEvent(QShowEvent *e) {
    QWidget::showEvent(e);
    lastDial_ = -2;
    refresh();
}

void PowerCurveBox::startStop() {
    if (run_.running()) { run_.stop(tr("Stopped.")); return; }
    if (!host_.dialBand) return;
    const int b = host_.dialBand();
    if (b < 0) { say(tr("Tune to a band first."), true); return; }
    const QString no = host_.radio.refuse();
    if (!no.isEmpty()) { say(no, true); return; }
    if (!host_.confirm(tr("This transmits a carrier on %1 for about 15 seconds, from "
                          "low power up to FULL power.\n\n"
                          "Connect a dummy load, and take the amplifier out of line: "
                          "full power would go straight into it.").arg(bandName(b))))
        return;
    if (run_.running()) return;
    runBand_ = b;
    band_->setCurrentIndex(band_->findData(b));
    const QString why = host_.dialBand() == b ? run_.start() : tr("You changed the band.");
    if (!why.isEmpty()) { runBand_ = -1; say(why, true); }
    refresh();
}

void PowerCurveBox::done(const QString &note, bool ok) {
    const int b = runBand_;
    runBand_ = -1;
    if (ok) {
        host_.save(b, {run_.points(), QDateTime::currentDateTime()});
        say(tr("%1 is measured: %2 W at full drive.").arg(bandName(b))
                .arg(watts(run_.points().back().watts * host_.trim(b))));
    } else {
        say(note + QLatin1Char(' ') + tr("Nothing was saved."), true);
    }
    refresh();
}

void PowerCurveBox::refresh() {
    const bool on = run_.running();
    const int dial = host_.dialBand ? host_.dialBand() : -1;
    if (!on && dial != lastDial_) {         // follow the dial, once per change
        lastDial_ = dial;
        const QSignalBlocker q(band_);
        if (dial >= 0) band_->setCurrentIndex(band_->findData(dial));
    }
    go_->setText(on ? tr("Stop") : dial >= 0 ? tr("Measure %1").arg(bandName(dial)) : tr("Measure"));
    go_->setEnabled(host_.dialBand != nullptr);
    band_->setEnabled(!on);
    top_->setEnabled(inWatts_->isChecked());

    const int b = band_->currentData().toInt();
    Curve c;
    if (host_.curve) c = host_.curve(b);
    clear_->setEnabled(!on && !c.points.empty());
    if (on) c.points = run_.points();
    const double k = host_.trim ? host_.trim(b) : 1.0;
    for (PowerPoint &p : c.points) p.watts *= k;
    view_->line.clear();
    view_->dots.clear();
    view_->marks.clear();
    view_->empty = tr("%1 is not measured yet.").arg(bandName(b));
    QString t;
    if (!c.points.empty()) {
        for (int r = 0; r <= 255 && !on; ++r) view_->line.push_back(wattsAt(c.points, host_.part(r, b)));
        // A dot belongs on the line only while PA Gain is what it was.
        for (const PowerPoint &p : c.points)
            if (on || std::abs(host_.part(p.raw, b) - p.part) < 0.002) view_->dots.push_back(p);
        if (!on) {
            t = tr("Measured %1.").arg(c.when.toString(QStringLiteral("yyyy-MM-dd HH:mm")));
            if (b == dial) {
                const int d = host_.driveRaw(), n = host_.tuneRaw();
                view_->marks = {{QString(), d, QColor(255, 154, 60)}, {QString(), n, QColor(160, 220, 110)}};
                const auto w = [&](int r) { return watts(view_->line[std::size_t(std::clamp(r, 0, 255))]); };
                t += QLatin1Char(' ') + tr("<span style='color:#ff9a3c'>Drive %1 % is about %2 W.</span> "
                        "<span style='color:#a0dc6e'>Tune %3 % is about %4 W.</span>")
                        .arg(qRound(d / 2.55)).arg(w(d)).arg(qRound(n / 2.55)).arg(w(n));
            }
        }
    }
    info_->setText(t);
    view_->update();
}

}  // namespace lyra::ui
