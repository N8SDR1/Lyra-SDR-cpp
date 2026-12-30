// Lyra — SWR sweep panel: pick a band, a range and a power, and plot the SWR.
//
// The line is green, amber or red by how good the match is.  Sweeps can be
// saved and one can be laid behind the live one.  tx/SwrSweep.h does the work.
#pragma once

#include <QDateTime>
#include <QString>
#include <QWidget>

#include <functional>
#include <vector>

#include "tx/SwrSweep.h"

class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QPushButton;
class QSpinBox;
class QTimer;
class QToolButton;

namespace lyra::ui {

class SwrSweepPanel : public QWidget {
    Q_OBJECT
public:
    struct Host {
        lyra::tx::SwrSweep::Radio        radio;
        std::function<bool(double)>      inHamBand;     // for the region set in Lyra
        std::function<quint32()>         dialHz;
        std::function<void(quint32)>     tune;          // moves the dial
        std::function<QString()>         antenna;       // name for a saved sweep
        std::function<int()>             maxPowerPct;   // the Max Drive setting
        std::function<double()>          protectLimit;  // 0 = not active on Tune
        std::function<bool(const QString &)> confirm;   // "it will transmit" question
    };
    struct Saved {
        QString   band, antenna;
        QDateTime when;
        int       powerPct = 0;
        double    watts = 0.0;
        std::vector<lyra::tx::SweepPoint> points;
        QString title() const;
    };

    explicit SwrSweepPanel(QWidget *parent = nullptr);

    void setHost(Host h);
    lyra::tx::SwrSweep *sweep() { return &sweep_; }
    bool busy() const { return moving_ || sweep_.running(); }

    // Hooks from the radio.
    void onKeyIntent()   { sweep_.keyedByOther(); }
    void onDialMoved();

    // 0 good, 1 marginal, 2 bad.
    static int grade(double swr) { return swr <= 1.5 ? 0 : swr < 2.5 ? 1 : 2; }
    static constexpr double kGoodTo = 1.5, kBadFrom = 2.5;

    // The steps from `loHz` to `hiHz`, only those inside a ham band and kept
    // 1 kHz clear of its edges.  60 m is left out: it is channels.
    static std::vector<quint32> steps(double loHz, double hiHz, int count,
                                      const std::function<bool(double)> &inBand);
    const std::vector<Saved> &saved() const { return saved_; }

signals:
    void busyChanged(bool on);

protected:
    void paintEvent(QPaintEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void mousePressEvent(QMouseEvent *e) override;
    void leaveEvent(QEvent *e) override;
    void hideEvent(QHideEvent *e) override;
    void showEvent(QShowEvent *e) override;
    QSize sizeHint() const override { return {560, 380}; }

private:
    void pickBand(int row);
    void setRange(double loHz, double hiHz, bool remember);
    void rangeEdited();
    void wholeBand();
    void aroundDial();
    void startStop();
    void begin();
    void done(const QString &note, bool ok);
    void refresh();
    void save();
    void loadSaved();
    void storeSaved() const;
    void fillSavedList();
    void say(const QString &t, bool bad = false);
    QRect plotRect() const;
    double topSwr() const;

    Host               host_;
    lyra::tx::SwrSweep sweep_;
    QComboBox      *band_   = nullptr;
    QDoubleSpinBox *from_   = nullptr, *to_ = nullptr;
    QToolButton    *whole_  = nullptr, *around_ = nullptr;
    QComboBox      *steps_  = nullptr, *stopAt_ = nullptr, *savedBox_ = nullptr;
    QSpinBox       *power_  = nullptr;
    QPushButton    *go_     = nullptr;
    QToolButton    *save_   = nullptr, *del_ = nullptr;
    QLabel         *note_   = nullptr;
    QWidget        *controls_ = nullptr;

    std::vector<lyra::tx::SweepPoint> shown_;   // the last sweep
    QString  shownBand_, shownAntenna_;
    int      shownPct_ = 0;
    std::vector<Saved> saved_;
    int      behind_ = -1;                      // saved sweep drawn in gray
    double   viewLo_ = 0.0, viewHi_ = 0.0;
    double   heldBy_ = 0.0;                     // SWR protection limit in charge
    quint32  returnTo_ = 0;                     // dial before we moved it
    bool     moving_ = false, tuning_ = false;
    lyra::tx::SwrSweep::Plan plan_;
    QPoint   mouse_{-1, -1};
};

}  // namespace lyra::ui
