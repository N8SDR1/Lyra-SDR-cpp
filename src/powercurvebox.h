// Lyra — Settings > PA Gain > Power curve: measures a band and draws the
// watts against the Drive percent.  tx/PowerRun.h does the work.
#pragma once

#include <QDateTime>
#include <QString>
#include <QWidget>

#include <functional>
#include <vector>

#include "tx/PowerRun.h"

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QPushButton;

namespace lyra::ui {

class CurveView;

class PowerCurveBox : public QWidget {
    Q_OBJECT
public:
    struct Curve {
        std::vector<lyra::tx::PowerPoint> points;
        QDateTime when;
    };
    struct Host {
        lyra::tx::PowerRun::Radio           radio;
        std::function<int()>                dialBand;       // -1 = none
        std::function<Curve(int)>           curve;
        std::function<void(int, const Curve &)> save;       // no points = forget it
        std::function<double(int, int)>     part;           // drive 0..255, band
        std::function<double(int)>          trim;           // PWR meter calibration
        std::function<int()>                driveRaw, tuneRaw;   // on the dial's band
        std::function<bool(const QString &)> confirm;       // "it will transmit"
        std::function<bool()>               inWatts;        // the sliders
        std::function<void(bool)>           setInWatts;
        std::function<double()>             top;            // 0 = full power
        std::function<void(double)>         setTop;
    };

    explicit PowerCurveBox(QWidget *parent = nullptr);

    void setHost(Host h);
    lyra::tx::PowerRun *run() { return &run_; }
    void onKeyIntent() { run_.keyedByOther(); }
    void onDialMoved();

protected:
    void hideEvent(QHideEvent *e) override;
    void showEvent(QShowEvent *e) override;

private:
    void startStop();
    void done(const QString &note, bool ok);
    void refresh();
    void say(const QString &t, bool bad = false);

    Host host_;
    lyra::tx::PowerRun run_;
    QComboBox   *band_ = nullptr;
    QPushButton *go_ = nullptr, *clear_ = nullptr;
    QLabel      *note_ = nullptr, *info_ = nullptr;
    CurveView   *view_ = nullptr;
    QCheckBox   *inWatts_ = nullptr;
    QDoubleSpinBox *top_ = nullptr;
    int          runBand_ = -1, lastDial_ = -2;
};

}  // namespace lyra::ui
