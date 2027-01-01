// Lyra — the Drive and Tune sliders in watts (optional, off by default).
//
// Only how the sliders read.  The radio, the saved settings, TCI and MIDI
// keep the same 0..255 / percent values as always; this turns them into the
// watts that were measured on the band (tx/PowerRun.h) and back.
//
// Everything comes in through DriveWattsLinks, so it can be tested alone.
#pragma once

#include <QObject>
#include <QTimer>

#include <array>
#include <functional>
#include <vector>

namespace lyra::ui {

struct DriveWattsLinks {
    std::function<bool()>             enabled;
    std::function<double()>           top;      // the operator's slider top, 0 = full power
    // Watts at every drive 0..255 as things are now; empty = show percent.
    std::function<std::vector<double>()> watts;
};

class DriveWatts : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool   active READ active NOTIFY changed)
    Q_PROPERTY(double top    READ top    NOTIFY changed)    // slider end, watts
    Q_PROPERTY(int    rev    READ rev    NOTIFY changed)    // for QML bindings
public:
    explicit DriveWatts(DriveWattsLinks links, QObject *parent = nullptr);

    bool   active() const { return active_; }
    double top() const { return top_; }
    int    rev() const { return rev_; }

    Q_INVOKABLE double ofRaw(int raw) const;
    Q_INVOKABLE double ofPct(int pct) const { return ofRaw(rawOfPct(pct)); }
    // The setting nearest to those watts.
    Q_INVOKABLE int rawFor(double watts) const { return nearest(watts, false); }
    Q_INVOKABLE int pctFor(double watts) const { return nearest(watts, true); }
    // A wheel click: about that many watts, and always at least one step.
    Q_INVOKABLE int rawStep(int raw, double watts) const { return stepped(raw, watts, false); }
    Q_INVOKABLE int pctStep(int pct, double watts) const { return stepped(pct, watts, true); }

    static int rawOfPct(int pct);

public slots:
    void refresh();                         // now
    void refreshSoon() { soon_.start(); }   // once, when things have settled

signals:
    void changed();

private:
    int    nearest(double watts, bool pct) const;
    int    stepped(int at, double watts, bool pct) const;
    double level(int at, bool pct) const;

    DriveWattsLinks l_;
    QTimer soon_;
    std::array<double, 256> w_{};           // never falls as the drive rises
    bool   active_ = false;
    double top_ = 0.0;
    int    rev_ = 0;
};

}  // namespace lyra::ui
