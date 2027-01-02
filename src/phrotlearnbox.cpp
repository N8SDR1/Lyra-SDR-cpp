// Lyra — "Learn my voice".  See phrotlearnbox.h.

#include "phrotlearnbox.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QPointer>
#include <QProgressBar>
#include <QPushButton>
#include <QThread>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <utility>

namespace lyra::ui {

using lyra::tx::PhrotCapture;
using lyra::tx::phrotCapture;

// The same typical moment of speech, now and with the new setting.
class WaveView : public QWidget {
public:
    using QWidget::QWidget;
    void setWaves(std::vector<float> a, std::vector<float> b) {
        a_ = std::move(a); b_ = std::move(b);
        update();
    }
    QSize sizeHint() const override { return {300, 96}; }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.fillRect(rect(), QColor(12, 20, 28));
        float top = 1e-6f;
        for (const auto *w : {&a_, &b_}) for (float v : *w) top = std::max(top, std::abs(v));
        const int half = width() / 2;
        draw(p, QRect(0, 0, half - 2, height()), a_, top, tr("Now"), QColor(255, 154, 60));
        draw(p, QRect(half + 2, 0, width() - half - 2, height()), b_, top, tr("New"), QColor(0, 229, 255));
    }
private:
    static void draw(QPainter &p, const QRect &r, const std::vector<float> &w,
                     float top, const QString &name, const QColor &c) {
        const double mid = r.center().y(), amp = r.height() * 0.44;
        p.setPen(QColor(42, 74, 90));
        p.drawLine(r.left(), int(mid), r.right(), int(mid));
        if (w.size() > 1) {
            float hi = 0, lo = 0;
            QPainterPath path;
            for (std::size_t i = 0; i < w.size(); ++i) {
                hi = std::max(hi, w[i]); lo = std::min(lo, w[i]);
                const QPointF q(r.left() + double(r.width()) * double(i) / double(w.size() - 1),
                                mid - amp * w[i] / top);
                if (i) path.lineTo(q); else path.moveTo(q);
            }
            p.setPen(QPen(c.darker(170), 1, Qt::DashLine));
            for (float v : {hi, lo})
                p.drawLine(QPointF(r.left(), mid - amp * v / top), QPointF(r.right(), mid - amp * v / top));
            p.setPen(QPen(c, 1.2));
            p.drawPath(path);
        }
        p.setPen(QColor(205, 217, 229));
        p.drawText(r.adjusted(5, 2, 0, 0), Qt::AlignLeft | Qt::AlignTop, name);
    }
    std::vector<float> a_, b_;
};

PhrotLearnBox::PhrotLearnBox(Links links, QWidget *parent)
    : QWidget(parent), l_(std::move(links)) {
    auto *v = new QVBoxLayout(this);
    v->setContentsMargins(0, 0, 0, 0);
    auto *row = new QHBoxLayout;
    go_  = new QPushButton(tr("Learn my voice"), this);
    use_ = new QPushButton(this);
    use_->hide();
    row->addWidget(go_);
    row->addWidget(use_);
    row->addStretch(1);
    v->addLayout(row);
    bar_ = new QProgressBar(this);
    bar_->setRange(0, PhrotCapture::kSpeechSeconds);
    bar_->setFormat(tr("%v of %m seconds of speech"));
    bar_->hide();
    v->addWidget(bar_);
    text_ = new QLabel(this);
    text_->setWordWrap(true);
    v->addWidget(text_);
    view_ = new WaveView(this);
    view_->setMinimumHeight(96);
    view_->hide();
    v->addWidget(view_);

    timer_.setInterval(200);
    connect(&timer_, &QTimer::timeout, this, &PhrotLearnBox::tick);
    connect(go_, &QPushButton::clicked, this, [this]() {
        if (work_) { cancel_->store(true); go_->setEnabled(false); }
        else if (listening_) finish(tr("Stopped. Nothing was changed."));
        else begin();
    });
    connect(use_, &QPushButton::clicked, this, [this]() {
        l_.use(bestHz_);
        use_->hide();
        text_->setText(tr("In use: %1 Hz. To keep it with your TX profile, save the "
                          "profile.").arg(bestHz_, 0, 'f', 0));
    });
    idleUi();
    text_->setText(tr("Talk for about a minute and Lyra finds the best setting for your "
                      "voice and mic. Nothing is transmitted. Turn the receiver down or "
                      "use headphones, so the mic hears only you."));
}

PhrotLearnBox::~PhrotLearnBox() {
    if (listening_) phrotCapture().stop();
    if (work_) {
        cancel_->store(true);
        work_->wait();
        delete work_;
    }
}

void PhrotLearnBox::idleUi() {
    go_->setText(tr("Learn my voice"));
    go_->setEnabled(true);
    bar_->hide();
}

void PhrotLearnBox::begin() {
    if (const QString why = l_.whyNot(); !why.isEmpty()) { text_->setText(why); return; }
    use_->hide();
    view_->hide();
    listening_ = true;
    quietTicks_ = ticks_ = 0;
    lastBlocks_ = phrotCapture().blocks();
    phrotCapture().start();
    go_->setText(tr("Stop"));
    bar_->setValue(0);
    bar_->show();
    text_->setText(tr("Talk the way you do on the air. Pauses don't count."));
    timer_.start();
}

void PhrotLearnBox::finish(const QString &message) {
    timer_.stop();
    phrotCapture().stop();
    listening_ = false;
    idleUi();
    text_->setText(message);
}

void PhrotLearnBox::tick() {
    auto &cap = phrotCapture();
    if (const QString why = l_.whyNot(); !why.isEmpty()) { finish(why); return; }
    const unsigned b = cap.blocks();
    quietTicks_ = b == lastBlocks_ ? quietTicks_ + 1 : 0;
    lastBlocks_ = b;
    if (quietTicks_ > 10) {
        finish(tr("No audio is coming from the mic. Press Start to connect the radio, "
                  "then try again."));
        return;
    }
    bar_->setValue(int(cap.speechSeconds()));
    if (cap.clipped())
        text_->setText(tr("Your mic is overloading now and then. The result is better "
                          "if you talk a little softer or further away."));
    else if (++ticks_ > 50 && cap.speechSeconds() < 1.0)
        text_->setText(tr("I can't hear you yet. Check the mic."));
    if (cap.full()) analyze();
    else if (ticks_ > 5 * 60 * 5)
        finish(tr("Too little speech in five minutes, so I stopped. Nothing was changed."));
}

void PhrotLearnBox::analyze() {
    timer_.stop();
    auto voice = std::make_shared<std::vector<float>>(phrotCapture().stop());
    listening_ = false;
    text_->setText(tr("Working out the best setting…"));
    bar_->hide();
    cancel_ = std::make_shared<std::atomic<bool>>(false);
    auto result = std::make_shared<lyra::tx::PhrotResult>();
    const double now = l_.nowHz();
    const auto band = l_.band();
    work_ = QThread::create([voice, result, now, band, c = cancel_]() {
        *result = lyra::tx::learnPhrot(*voice, PhrotCapture::kRate, now, band, c.get());
    });
    connect(work_, &QThread::finished, this, [this, result]() {
        work_->deleteLater();
        work_ = nullptr;
        idleUi();
        showResult(*result);
    });
    work_->start(QThread::LowPriority);
}

void PhrotLearnBox::showResult(const lyra::tx::PhrotResult &r) {
    if (!r.ok) {
        text_->setText(cancel_->load() ? tr("Stopped. Nothing was changed.")
                                       : tr("There was too little speech. Try again."));
        return;
    }
    bestHz_ = r.bestHz;
    view_->setWaves(r.nowWave, r.bestWave);
    view_->show();
    const double now = l_.nowHz();
    const QString nowName = now > 0.0 ? tr("%1 Hz").arg(now, 0, 'f', 0) : tr("off");
    if (r.gainDb() < 0.2) {
        text_->setText(now <= 0.0
            ? tr("The phase rotator would hardly help your voice, so off is fine.")
            : tr("Your setting (%1) is already right for your voice.").arg(nowName));
        return;
    }
    text_->setText(tr("Best for your voice: <b>%1 Hz</b> (now: %2). Up to about <b>%3 dB</b> more "
                      "average power for the same peaks. Unevenness: %4 % now, %5 % new.")
                       .arg(r.bestHz, 0, 'f', 0).arg(nowName)
                       .arg(r.gainDb(), 0, 'f', 1)
                       .arg(r.now.uneven * 100, 0, 'f', 0)
                       .arg(r.best.uneven * 100, 0, 'f', 0));
    use_->setText(tr("Use %1 Hz").arg(r.bestHz, 0, 'f', 0));
    use_->show();
}

} // namespace lyra::ui
