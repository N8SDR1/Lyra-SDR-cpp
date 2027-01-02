// Lyra — measures how many watts each drive setting makes on one band.
//
// Keys once into a dummy load and steps a steady tune carrier from low to
// full drive, noting the forward power at each step.  It uses a drive of its
// own; the operator's Drive and Tune settings are never changed.  Anything
// else that keys, unkeys or tunes the radio ends it, and so does a bad SWR.
//
// The radio is a set of functions, so all of this can be tested without one.
#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QString>
#include <QTimer>

#include <functional>
#include <vector>

namespace lyra::tx {

struct PowerPoint {
    int    raw   = 0;       // drive setting 0..255 it was measured at
    double part  = 0.0;     // what the radio was told, 0..1, after PA Gain
    double watts = 0.0;     // as the radio reports it, before the meter trim
};

// Watts at `part`, straight between the points, from nothing at zero.
double wattsAt(const std::vector<PowerPoint> &curve, double part);

class PowerRun : public QObject {
    Q_OBJECT
public:
    struct Radio {
        std::function<QString()>     refuse;    // why it may not transmit now, or empty
        std::function<void(bool)>    carrier;   // arm / disarm the steady carrier
        std::function<bool(int)>     drive;     // 0..255; true = it had to change it
        std::function<double(int)>   part;      // that drive as 0..1, after PA Gain
        std::function<bool()>        coarse;    // only 16 power steps in hardware
        std::function<void(bool)>    key;
        std::function<bool()>        wanted;    // transmit still asked for
        std::function<bool()>        onAir;
        std::function<double()>      fwdW, revW;
        std::function<QString()>     protection;  // SWR protection acted: its text
    };

    explicit PowerRun(QObject *parent = nullptr);

    void setRadio(Radio r) { radio_ = std::move(r); }
    bool running() const { return state_ != State::Idle; }

    QString start();                    // empty when it started, else why not
    void stop(const QString &why);      // ends it and unkeys
    // Somebody else keyed the radio: let go of the carrier, leave them keyed.
    void keyedByOther();

    const std::vector<PowerPoint> &points() const { return pts_; }
    int  stepCount() const { return int(raw_.size()); }

    // Low to full.  With coarse hardware: both sides of each of its steps.
    static std::vector<int> steps(const std::function<double(int)> &part, bool coarse);

    static constexpr int    kTickMs     = 25;
    static constexpr int    kSettleMs   = 200;
    static constexpr int    kPointMaxMs = 900;
    static constexpr int    kKeyWaitMs  = 2000;
    static constexpr int    kLongestMs  = 60000;
    static constexpr double kMaxSwr     = 2.0;     // a dummy load is far better
    static constexpr double kFloorW     = 0.3;

signals:
    void progress();
    void finished(const QString &note, bool ok);

private:
    enum class State { Idle, Keying, Running, Unkeying };
    void tick();
    void moveTo(int i);
    void accept(double watts);
    void end(const QString &note, bool ok, bool unkey);

    Radio   radio_;
    State   state_ = State::Idle;
    std::vector<int>        raw_;
    std::vector<PowerPoint> pts_;
    std::vector<double>     got_;
    int     cur_ = -1, badSwr_ = 0;
    bool    ownKey_ = false, ok_ = false;
    QString note_;
    QTimer  timer_;
    QElapsedTimer since_, total_;
};

}  // namespace lyra::tx
