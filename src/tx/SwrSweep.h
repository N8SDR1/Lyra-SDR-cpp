// Lyra — SWR sweep: steps a low-power tune carrier across part of a band and
// measures the SWR at each step.
//
// It keys once and starts in the middle, then works out to one end and to the
// other.  When the SWR passes the stop limit it goes no further that way, so
// it never pushes on into a bad match.  Anything else that keys, unkeys or
// tunes the radio ends it.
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

struct SweepPoint {
    quint32 hz  = 0;
    double  swr = 0.0;          // 0 = not measured
    double  watts = 0.0;
};

class SwrSweep : public QObject {
    Q_OBJECT
public:
    struct Radio {
        std::function<QString()>     refuse;    // why it may not transmit now, or empty
        std::function<void(bool)>    carrier;   // arm / disarm the tune carrier
        std::function<void(int)>     power;     // drive, percent
        std::function<void(quint32)> txHz;      // carrier frequency, dial untouched
        std::function<void(bool)>    key;
        std::function<bool()>        wanted;    // transmit still asked for
        std::function<bool()>        onAir;
        std::function<double()>      fwdW, revW;
        std::function<QString()>     protection;  // SWR protection acted: its text
    };
    struct Plan {
        std::vector<quint32> hz;        // ascending
        quint32 startHz = 0;            // begins at the step nearest this
        int     powerPct = 10;
        double  stopSwr  = 4.0;
    };

    explicit SwrSweep(QObject *parent = nullptr);

    void setRadio(Radio r) { radio_ = std::move(r); }
    bool running() const { return state_ != State::Idle; }

    // Empty when it started, else the reason it did not.
    QString start(const Plan &plan);
    // Ends it and unkeys.
    void stop(const QString &why);
    // Somebody else keyed the radio: let go of the carrier, leave them keyed.
    // Ignored for the sweep's own key-down.
    void keyedByOther();

    const std::vector<SweepPoint> &points() const { return pts_; }
    int  current() const { return cur_; }

    static double swrFrom(double fwdW, double revW);    // 0 = too little power

    // The lowest point; -1 when nothing was measured.
    static int best(const std::vector<SweepPoint> &p);
    // The stretch around the best point at or under `limit`.  `openLo/openHi`:
    // it was still under at the last step measured on that side.
    static bool width(const std::vector<SweepPoint> &p, double limit,
                      double *loHz, double *hiHz, bool *openLo, bool *openHi);

    static constexpr int    kTickMs      = 25;
    static constexpr int    kSettleMs    = 120;     // after each move
    static constexpr int    kPointMaxMs  = 700;
    static constexpr int    kKeyWaitMs   = 2000;
    static constexpr int    kLongestMs   = 90000;
    static constexpr double kFloorW      = 0.3;     // below this it is noise

signals:
    void progress();                    // a point was measured, or it moved on
    void finished(const QString &note, bool ok);

private:
    enum class State { Idle, Keying, Running, Unkeying };
    void tick();
    void moveTo(int i);
    void accept(double swr);
    void next(bool overLimit);
    void end(const QString &note, bool ok, bool unkey);

    Radio   radio_;
    Plan    plan_;
    State   state_ = State::Idle;
    std::vector<SweepPoint> pts_;
    std::vector<double>     got_;
    double  watts_ = 0.0;
    int     startAt_ = 0, cur_ = -1, dir_ = -1;
    int     over_ = 0, blind_ = 0;
    bool    cutLo_ = false, cutHi_ = false;
    bool    ownKey_ = false;
    QString note_;
    bool    ok_ = false;
    QTimer  timer_;
    QElapsedTimer since_, total_;
};

}  // namespace lyra::tx
