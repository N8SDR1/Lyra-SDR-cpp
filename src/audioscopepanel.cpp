#include "audioscopepanel.h"

#include <QActionGroup>
#include <QComboBox>
#include <QContextMenuEvent>
#include <QHBoxLayout>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QSettings>
#include <QTimer>
#include <QToolButton>
#include <QWheelEvent>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>

using lyra::dsp::AudioScopeAnalysis;
using lyra::dsp::AudioScopeFeed;

namespace lyra::ui {

namespace {
constexpr int    kFrameMs  = 40;
constexpr int    kFoot     = 16;            // line of numbers under the spectrum
constexpr double kReachDown = 40.0;         // dB under the strongest
const QColor kBack(0x0b, 0x16, 0x20), kGrid(0x1d, 0x34, 0x42);
const QColor kRx(0x5d, 0xca, 0xa5), kTx(0xf0, 0x95, 0x95);
const QColor kPeak(0xfa, 0xc7, 0x75), kText(0x9f, 0xb6, 0xc4), kRef(0xa8, 0xb0, 0xb6);

QString key(const char *k) { return QStringLiteral("audioScope/%1").arg(QLatin1String(k)); }
bool isCw(const QString &m) { return m.startsWith(QLatin1String("CW")); }
bool isPlain(const QString &m) {
    return m == QLatin1String("USB") || m == QLatin1String("LSB")
        || m.startsWith(QLatin1String("DIG"));
}
QString hzText(double hz) {
    return hz < 1000.0 ? AudioScopePanel::tr("%1 Hz").arg(qRound(hz))
                       : AudioScopePanel::tr("%1 kHz").arg(hz / 1000.0, 0, 'f', 2);
}
}  // namespace

int AudioScopePanel::spanFor(int hiHz) {
    for (int s : {1000, 1500, 2000, 3000, 4000, 5000, 6000, 8000, 10000, 12000, 16000})
        if (hiHz * 1.15 <= s) return s;
    return 20000;
}

AudioScopePanel::AudioScopePanel(AudioScopeFeed *feed, QWidget *parent)
    : QWidget(parent), feed_(feed) {
    QSettings s;
    show_     = std::clamp(s.value(key("show"), 0).toInt(), 0, 2);
    source_   = std::clamp(s.value(key("source"), 0).toInt(), 0, 2);
    peakMode_ = std::clamp(s.value(key("peak"), 1).toInt(), 0, 2);
    smooth_   = std::clamp(s.value(key("smooth"), 1).toInt(), 0, 2);
    topDb_    = std::clamp(s.value(key("top"), 1).toInt(), -60, 1);
    range_    = std::clamp(s.value(key("range"), 70).toInt(), 30, 110);
    marks_    = std::clamp(s.value(key("marks"), 4).toInt(), 0, 8);
    timeMs_   = s.value(key("timeMs"), 20).toInt();

    setMinimumSize(240, 160);
    setMouseTracking(true);
    bar_ = new QWidget(this);
    auto *h = new QHBoxLayout(bar_);
    h->setContentsMargins(6, 2, 6, 4);
    h->setSpacing(6);
    options_ = new QToolButton(bar_);
    options_->setText(tr("Options ▾"));
    options_->setPopupMode(QToolButton::InstantPopup);
    options_->setStyleSheet(QStringLiteral("QToolButton::menu-indicator{image:none;}"));
    options_->setToolTip(tr("What the scope shows and how. A right-click on the "
                            "picture opens the same list."));
    time_ = new QComboBox(bar_);
    for (int ms : {5, 10, 20, 50, 100}) time_->addItem(tr("%1 ms").arg(ms), ms);
    if (time_->findData(timeMs_) < 0) timeMs_ = 20;
    time_->setCurrentIndex(time_->findData(timeMs_));
    time_->setToolTip(tr("Time across the waveform. Short shows tones, long "
                         "shows words."));
    holdBtn_ = new QToolButton(bar_);
    holdBtn_->setText(tr("Hold"));
    holdBtn_->setCheckable(true);
    holdBtn_->setToolTip(tr("Freezes the picture. A click on the picture does "
                            "the same."));
    cmpBtn_ = new QToolButton(bar_);
    cmpBtn_->setText(tr("Compare"));
    cmpBtn_->setCheckable(true);
    cmpBtn_->setToolTip(tr("Keeps the spectrum you see now as a gray line behind "
                           "the live one. Press again to remove it."));
    h->addWidget(options_);
    h->addWidget(time_);
    h->addStretch(1);
    h->addWidget(cmpBtn_);
    h->addWidget(holdBtn_);
    for (QWidget *w : std::initializer_list<QWidget *>{options_, time_, holdBtn_, cmpBtn_})
        w->setFocusPolicy(Qt::NoFocus);     // the space bar keys the radio
    auto *v = new QVBoxLayout(this);
    v->setContentsMargins(0, 0, 0, 0);
    v->addStretch(1);
    v->addWidget(bar_);

    connect(time_, &QComboBox::currentIndexChanged, this, [this](int) {
        timeMs_ = time_->currentData().toInt();
        QSettings().setValue(key("timeMs"), timeMs_);
        update();
    });
    connect(holdBtn_, &QToolButton::toggled, this, &AudioScopePanel::setHold);
    connect(cmpBtn_, &QToolButton::toggled, this, &AudioScopePanel::setCompare);
    buildMenu();
    options_->setMenu(menu_);

    timer_ = new QTimer(this);
    timer_->setInterval(kFrameMs);
    connect(timer_, &QTimer::timeout, this, &AudioScopePanel::tick);
    quiet_.start();
}

AudioScopePanel::~AudioScopePanel() {
    if (feed_) feed_->setOn(false);
}

void AudioScopePanel::buildMenu() {
    menu_ = new QMenu(this);
    auto group = [this](const QString &title, const char *k, int *var,
                        std::initializer_list<std::pair<QString, int>> items) {
        QMenu *m = menu_->addMenu(title);
        auto *g = new QActionGroup(m);
        for (const auto &it : items) {
            QAction *a = m->addAction(it.first);
            a->setCheckable(true);
            a->setChecked(*var == it.second);
            g->addAction(a);
            const int val = it.second;
            connect(a, &QAction::triggered, this, [this, var, val, k]() {
                *var = val;
                QSettings().setValue(key(k), val);
                if (var == &source_) an_.reset();
                update();
            });
        }
    };
    group(tr("Show"), "show", &show_,
          {{tr("Waveform and spectrum"), 0}, {tr("Waveform only"), 1},
           {tr("Spectrum only"), 2}});
    group(tr("Source"), "source", &source_,
          {{tr("Follow the radio (TX when you key)"), 0}, {tr("Receive only"), 1},
           {tr("Transmit only"), 2}});
    group(tr("Peak line"), "peak", &peakMode_,
          {{tr("Off"), 0}, {tr("Falls slowly"), 1}, {tr("Stays until cleared"), 2}});
    group(tr("Smoothing"), "smooth", &smooth_,
          {{tr("Light"), 0}, {tr("Medium"), 1}, {tr("Heavy"), 2}});
    group(tr("Level"), "top", &topDb_,
          {{tr("Automatic"), 1}, {tr("Top at 0 dBFS"), 0}, {tr("Top at -10 dBFS"), -10},
           {tr("Top at -20 dBFS"), -20}, {tr("Top at -30 dBFS"), -30},
           {tr("Top at -40 dBFS"), -40}});
    group(tr("Name the peaks"), "marks", &marks_,
          {{tr("Off"), 0}, {tr("Strongest one"), 1}, {tr("Strongest 4"), 4},
           {tr("Strongest 8"), 8}});
    rangeMenu_ = menu_->addMenu(tr("Level range (or the mouse wheel)"));
    for (int db : {40, 55, 70, 90, 110}) {
        QAction *a = rangeMenu_->addAction(tr("%1 dB").arg(db));
        a->setCheckable(true);
        a->setData(db);
        connect(a, &QAction::triggered, this, [this, db]() { setRange(db); });
    }
    setRange(range_);
    menu_->addSeparator();
    menu_->addAction(tr("Clear the peak line"), this, [this]() {
        an_.clearPeak();
        update();
    });
}

void AudioScopePanel::setRange(int db) {
    db = std::clamp(db, 30, 110);
    if (db != range_) QSettings().setValue(key("range"), db);
    range_ = db;
    for (QAction *a : rangeMenu_->actions()) a->setChecked(a->data().toInt() == db);
    update();
}

void AudioScopePanel::setHold(bool on) {
    hold_ = on;
    const QSignalBlocker b(holdBtn_);
    holdBtn_->setChecked(on);
    update();
}

void AudioScopePanel::setCompare(bool on) {
    refDb_ = on ? an_.db() : std::vector<float>();
    update();
}

void AudioScopePanel::showEvent(QShowEvent *e) {
    QWidget::showEvent(e);
    an_.reset();
    live_ = false;
    if (feed_) {
        feed_->setOn(true);
        seen_ = from_ = feed_->written(src_);
    }
    timer_->start();
    emit runningChanged(true);
}

void AudioScopePanel::hideEvent(QHideEvent *e) {
    QWidget::hideEvent(e);
    timer_->stop();
    if (feed_) feed_->setOn(false);
    emit runningChanged(false);
}

void AudioScopePanel::tick() {
    if (hold_ || !feed_) return;
    if (state_) now_ = state_();
    const bool tx = source_ == 2 || (source_ == 0 && now_.tx);
    const auto src = tx ? AudioScopeFeed::Tx
                        : now_.rx2 ? AudioScopeFeed::Rx2 : AudioScopeFeed::Rx1;
    if (src != src_) {
        src_ = src;
        an_.reset();
        seen_ = from_ = feed_->written(src);
        live_ = false;
        shownPeak_ = shownAvg_ = AudioScopeAnalysis::kFloorDb;
    }
    const std::uint64_t c = feed_->written(src);
    if (c == seen_ || (tx && !now_.tx)) {       // nothing new
        if (live_ && quiet_.elapsed() > 400) {
            live_ = false;
            an_.reset();
        }
        if (!live_) seen_ = from_ = c;
        update();
        return;
    }
    // Wait for a full block of unbroken audio: a start or a gap inside the
    // block would smear across the whole spectrum and stick on the peak line.
    if (c - from_ < std::uint64_t(AudioScopeAnalysis::kFft)) return;
    seen_ = c;
    quiet_.restart();
    live_ = true;

    const int span = timeMs_ * AudioScopeFeed::kRate / 1000;
    feed_->latest(src, std::max(AudioScopeAnalysis::kFft, span + 2400), block_);
    static constexpr double kSmooth[] = {0.3, 0.65, 0.88};
    an_.update(block_, kSmooth[smooth_],
               peakMode_ == 1 ? 12.0 * kFrameMs / 1000.0 : 0.0);
    const int at = AudioScopeAnalysis::trigger(block_, span);
    wave_.assign(block_.begin() + at, block_.begin() + at + span);

    // Levels over the last 40 ms or so; the numbers fall slowly so they can be read.
    const std::vector<float> recent(block_.end() - 2048, block_.end());
    AudioScopeAnalysis::levels(recent, &peakDb_, &avgDb_);
    shownPeak_ = std::max(peakDb_, shownPeak_ - 0.6);
    shownAvg_ += 0.15 * (std::max(avgDb_, -100.0) - std::max(shownAvg_, -100.0));

    // Automatic height: up at once, down slowly.
    double pk = 0.0;
    for (float f : wave_) pk = std::max(pk, std::abs(double(f)));
    wavePk_ = std::max({pk * 1.1, wavePk_ * 0.985, 0.001});
    float top = float(AudioScopeAnalysis::kFloorDb);
    for (float d : an_.db()) top = std::max(top, d);
    specTop_ = std::max(double(top) + 8.0, specTop_ - 0.25);
    specTop_ = std::clamp(specTop_, -80.0, 6.0);
    update();
}

QRect AudioScopePanel::viewRect() const {
    return rect().adjusted(6, 4, -6, -(bar_->height() + 4));
}

QRect AudioScopePanel::waveRect() const {
    if (show_ == 2) return {};
    const QRect b = viewRect().adjusted(0, 18, 0, 0);
    return show_ == 1 ? b : QRect(b.left(), b.top(), b.width(), b.height() * 2 / 5);
}

QRect AudioScopePanel::specRect() const {
    if (show_ == 1) return {};
    const QRect b = viewRect().adjusted(0, 18, 0, 0);
    return show_ == 2 ? b : b.adjusted(0, b.height() * 2 / 5 + 6, 0, 0);
}

void AudioScopePanel::mousePressEvent(QMouseEvent *e) {
    if (e->button() == Qt::LeftButton && viewRect().contains(e->pos())) {
        setHold(!hold_);
        e->accept();
        return;
    }
    QWidget::mousePressEvent(e);
}

void AudioScopePanel::mouseMoveEvent(QMouseEvent *e) {
    mouse_ = e->pos();
    update();
}

void AudioScopePanel::leaveEvent(QEvent *) {
    mouse_ = QPoint(-1, -1);
    update();
}

void AudioScopePanel::wheelEvent(QWheelEvent *e) {
    if (!specRect().contains(e->position().toPoint()) || e->angleDelta().y() == 0) {
        QWidget::wheelEvent(e);
        return;
    }
    setRange(range_ + (e->angleDelta().y() > 0 ? -5 : 5));   // up = closer
    e->accept();
}

void AudioScopePanel::contextMenuEvent(QContextMenuEvent *e) {
    menu_->popup(e->globalPos());
}

void AudioScopePanel::paintEvent(QPaintEvent *) {
    QPainter p(this);
    QFont f = font();
    f.setPixelSize(11);
    p.setFont(f);
    const QRect v = viewRect();
    if (v.height() < 40) return;
    const int line = 16;
    QRect head(v.left(), v.top(), v.width(), line);
    const bool tx = src_ == AudioScopeFeed::Tx;

    QString who = tx ? (isPlain(now_.txMode) ? tr("TX, after ALC") : tr("TX, mic audio"))
                     : src_ == AudioScopeFeed::Rx2 ? tr("RX2") : tr("RX1");
    if (hold_) who += tr("  HELD");
    p.setPen(tx ? kTx : kRx);
    p.drawText(head, Qt::AlignLeft | Qt::AlignVCenter, who);
    p.setPen(kText);
    if (live_ && shownPeak_ > -100.0)
        p.drawText(head, Qt::AlignRight | Qt::AlignVCenter,
                   tr("Peak %1, average %2 dBFS").arg(qRound(shownPeak_))
                                                 .arg(qRound(shownAvg_)));

    if (show_ != 2) paintWave(p, waveRect());
    if (show_ != 1) paintSpectrum(p, specRect());
}

void AudioScopePanel::paintWave(QPainter &p, const QRect &r) const {
    p.fillRect(r, kBack);
    p.setPen(kGrid);
    for (int i = 1; i < 10; ++i) {
        const int x = r.left() + r.width() * i / 10;
        p.drawLine(x, r.top(), x, r.bottom());
    }
    const int mid = r.center().y();
    p.drawLine(r.left(), mid, r.right(), mid);
    if (!live_ || wave_.size() < 2 || r.width() < 10) {
        const bool tx = src_ == AudioScopeFeed::Tx;
        p.setPen(kText);
        p.drawText(r, Qt::AlignCenter,
                   tx ? (now_.tx && isCw(now_.txMode)
                             ? tr("CW has no audio to show")
                             : now_.tx ? tr("No transmit audio") : tr("Not transmitting"))
                      : tr("No receive audio"));
        return;
    }
    const double full = topDb_ > 0 ? wavePk_ : std::pow(10.0, topDb_ / 20.0);
    const double half = r.height() / 2.0 - 2.0;
    p.save();
    p.setClipRect(r);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(src_ == AudioScopeFeed::Tx ? kTx : kRx, 1.4));
    // One column at a time, lowest to highest, so long spans keep their peaks.
    const int n = int(wave_.size()), w = r.width();
    QPainterPath path;
    for (int x = 0; x < w; ++x) {
        const int a = int(qint64(x) * (n - 1) / w);
        const int b = std::max(a + 1, int(qint64(x + 1) * (n - 1) / w));
        float lo = wave_[a], hi = wave_[a];
        for (int i = a; i <= b && i < n; ++i) { lo = std::min(lo, wave_[i]); hi = std::max(hi, wave_[i]); }
        const double y1 = mid - lo / full * half, y2 = mid - hi / full * half;
        if (x == 0) path.moveTo(r.left(), y1);
        if (b - a > 2) { path.lineTo(r.left() + x, y1); path.lineTo(r.left() + x, y2); }
        else           path.lineTo(r.left() + x, mid - wave_[a] / full * half);
    }
    p.drawPath(path);
    p.restore();
}

void AudioScopePanel::paintSpectrum(QPainter &p, const QRect &r) const {
    const bool tx = src_ == AudioScopeFeed::Tx;
    const int lo = tx ? now_.txLoHz : now_.rxLoHz;
    const int hi = tx ? now_.txHiHz : now_.rxHiHz;
    const int span = spanFor(std::max(hi, 800));
    const QRect g = r.adjusted(0, 0, 0, -kFoot);
    p.fillRect(g, kBack);
    if (g.height() < 20) return;
    auto X = [&](double hz) { return g.left() + hz / span * g.width(); };
    const double top = topDb_ > 0 ? specTop_ : double(topDb_);
    auto Y = [&](double db) {
        return g.top() + std::clamp((top - db) / range_, 0.0, 1.0) * g.height();
    };
    p.fillRect(QRectF(X(lo), g.top(), X(std::min(hi, span)) - X(lo), g.height()),
               tx ? QColor(0x3a, 0x1f, 0x26) : QColor(0x14, 0x30, 0x40));

    const int step = span <= 2000 ? 250 : span <= 6000 ? 500 : span <= 12000 ? 1000 : 2000;
    for (int hz = step; hz < span; hz += step) {
        const int x = int(X(hz));
        p.setPen(kGrid);
        p.drawLine(x, g.top(), x, g.bottom());
    }
    for (int db = int(std::floor(top / 10.0)) * 10; db > top - range_; db -= 10) {
        const int y = int(Y(db));
        p.setPen(kGrid);
        p.drawLine(g.left(), y, g.right(), y);
        if (y > g.top() + 10 && y < g.bottom() - 4 && db % 20 == 0) {
            p.setPen(kText);
            p.drawText(g.left() + 3, y - 2, QString::number(db));
        }
    }

    const double binHz = AudioScopeAnalysis::binHz(AudioScopeFeed::kRate);
    auto curve = [&](const std::vector<float> &d) {
        QPainterPath path;
        const int last = std::min(int(d.size()) - 1, int(span / binHz) + 1);
        for (int i = 0; i <= last; ++i) {
            const QPointF pt(X(i * binHz), Y(d[std::size_t(i)]));
            i ? path.lineTo(pt) : path.moveTo(pt);
        }
        return path;
    };
    p.save();
    p.setClipRect(g);
    p.setRenderHint(QPainter::Antialiasing);
    if (!refDb_.empty()) {
        p.setPen(QPen(kRef, 1.3));
        p.drawPath(curve(refDb_));
    }
    if (live_) {
        const QColor c = tx ? kTx : kRx;
        const QPainterPath line = curve(an_.db());
        QPainterPath fill = line;
        fill.lineTo(fill.currentPosition().x(), g.bottom());
        fill.lineTo(g.left(), g.bottom());
        fill.closeSubpath();
        QColor soft = c;
        soft.setAlpha(60);
        p.fillPath(fill, soft);
        p.setPen(QPen(c, 1.3));
        p.drawPath(line);
        if (peakMode_ > 0) {
            p.setPen(QPen(kPeak, 1.0));
            p.drawPath(curve(an_.peakDb()));
        }
    }
    p.restore();
    if (live_ && marks_ > 0) {
        // On the peak line when there is one, so they stay as long as it does.
        const auto pts = AudioScopeAnalysis::peaks(
            peakMode_ > 0 ? an_.peakDb() : an_.db(), AudioScopeFeed::kRate, span,
            marks_, span / 14.0, 6.0);
        const QFontMetrics fm(p.font());
        QList<QRect> used;
        for (const auto &t : pts) {
            if (t.db < top - range_) continue;
            const QPointF at(X(t.hz), Y(t.db));
            p.setPen(Qt::NoPen);
            p.setBrush(kPeak);
            p.drawEllipse(at, 3.0, 3.0);
            const QString s = hzText(t.hz);
            QRect box(0, 0, fm.horizontalAdvance(s) + 4, fm.height());
            box.moveCenter(QPoint(int(at.x()), int(at.y()) - 11));
            box.moveLeft(std::clamp(box.left(), g.left(),
                                    std::max(g.left(), g.right() - box.width())));
            if (box.top() < g.top()) box.moveTop(int(at.y()) + 5);
            bool clash = false;                 // the stronger one keeps its name
            for (const QRect &u : used) clash = clash || u.intersects(box);
            if (clash) continue;
            used.append(box);
            p.setPen(kPeak);
            p.drawText(box, Qt::AlignCenter, s);
        }
        p.setBrush(Qt::NoBrush);
    }

    p.setPen(kText);
    for (int k = 1000; k < span; k += span > 8000 ? 2000 : 1000)
        p.drawText(int(X(k)) + 3, g.bottom() - 3, tr("%1k").arg(k / 1000));
    if (g.contains(mouse_)) {
        const double hz = double(mouse_.x() - g.left()) / g.width() * span;
        const double db = top - double(mouse_.y() - g.top()) / g.height() * range_;
        p.setPen(QPen(kText, 1, Qt::DotLine));
        p.drawLine(mouse_.x(), g.top(), mouse_.x(), g.bottom());
        p.setPen(Qt::white);
        p.drawText(g.adjusted(0, 2, -4, 0), Qt::AlignRight | Qt::AlignTop,
                   tr("%1, %2 dBFS").arg(hzText(hz)).arg(qRound(db)));
        p.setPen(kText);
    }
    if (!live_) return;
    const QRect f(r.left(), g.bottom() + 1, r.width(), kFoot);
    const auto t = an_.strongest(AudioScopeFeed::kRate);
    if (t.hz > 0.0)
        p.drawText(f, Qt::AlignLeft | Qt::AlignVCenter,
                   tr("Strongest %1, %2 dBFS").arg(hzText(t.hz)).arg(qRound(t.db)));
    double a = 0.0, b = 0.0;
    if (an_.reach(AudioScopeFeed::kRate, kReachDown, &a, &b))
        p.drawText(f, Qt::AlignRight | Qt::AlignVCenter,
                   tr("Audio %1 to %2").arg(hzText(a), hzText(b)));
}

}  // namespace lyra::ui
