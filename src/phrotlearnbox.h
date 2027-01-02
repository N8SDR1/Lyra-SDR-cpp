// Lyra — the "Learn my voice" part of Settings > TX > Phase Rotator.
#pragma once

#include "tx/PhrotLearn.h"

#include <QTimer>
#include <QWidget>

#include <atomic>
#include <functional>
#include <memory>

class QLabel;
class QProgressBar;
class QPushButton;
class QThread;

namespace lyra::ui {

class WaveView;

class PhrotLearnBox : public QWidget {
    Q_OBJECT
public:
    struct Links {
        std::function<double()>     nowHz;      // 0 = rotator off
        std::function<void(double)> use;        // set it and switch it on
        std::function<QString()>    whyNot;     // empty = ready to learn
        std::function<lyra::tx::PhrotBand()> band;   // TX filter edges
    };
    explicit PhrotLearnBox(Links links, QWidget *parent = nullptr);
    ~PhrotLearnBox() override;

private:
    void begin();
    void tick();
    void finish(const QString &message);        // stop listening, no result
    void analyze();
    void showResult(const lyra::tx::PhrotResult &r);
    void idleUi();

    Links         l_;
    QPushButton  *go_  = nullptr;
    QPushButton  *use_ = nullptr;
    QProgressBar *bar_ = nullptr;
    QLabel       *text_ = nullptr;
    WaveView     *view_ = nullptr;
    QTimer        timer_;
    QThread      *work_ = nullptr;
    std::shared_ptr<std::atomic<bool>> cancel_;
    unsigned      lastBlocks_ = 0;
    int           quietTicks_ = 0, ticks_ = 0;
    double        bestHz_ = 0.0;
    bool          listening_ = false;
};

} // namespace lyra::ui
