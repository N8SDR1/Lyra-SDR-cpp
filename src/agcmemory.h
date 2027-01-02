// Lyra — AGC remembered per band and mode (optional, off by default).
//
// Off: one AGC setting for everything.  On: every band + mode family
// (SSB, CW, Digital, AM ...) keeps its own AGC speed, threshold and Auto
// flag and offset.  Arriving on a pair that has none keeps the AGC in use and stores
// that as its own.  While Auto tracks the noise the threshold moves by
// itself, so only a threshold set by hand is stored.
//
// The engine, band and mode come in through AgcMemoryLinks (built in
// MainWindow), so the rules can be tested without a radio or WDSP.
// RX2 shares RX1's AGC, so the pair is always RX1's.

#pragma once

#include <QObject>
#include <QString>
#include <QTimer>

#include <functional>

namespace lyra::ui {

struct AgcMemoryLinks {
    // Settings path of the current band + mode, without a trailing slash.
    // Empty = leave AGC alone (Remote is connected).
    std::function<QString()>             key;
    std::function<QString()>             speed;
    std::function<void(const QString &)> setSpeed;
    std::function<double()>              thresholdDb;
    std::function<void(double)>          setThresholdDb;   // also ends Auto
    std::function<bool()>                autoOn;
    std::function<void(bool)>            setAutoOn;
    std::function<double()>              offsetDb;         // Auto's offset
    std::function<void(double)>          setOffsetDb;
    // What Auto gives back when it is turned off; not audible by itself.
    std::function<void(double)>          setManualThresholdDb;
};

class AgcMemory : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY enabledChanged)
public:
    explicit AgcMemory(AgcMemoryLinks links, QObject *parent = nullptr);
    ~AgcMemory() override;
    static AgcMemory *instance() { return s_self; }

    bool enabled() const { return enabled_; }
    Q_INVOKABLE void setEnabled(bool on);

public slots:
    void onPlaceChanged();      // band or mode changed
    void onAgcChanged();        // speed, threshold or Auto changed

signals:
    void enabledChanged();

private:
    void save();
    bool recall();              // false = nothing stored for key_
    void fillOffsets();         // pairs stored before offsets were kept

    static AgcMemory *s_self;
    AgcMemoryLinks l_;
    QTimer         firstStore_; // a new pair is stored once it has settled
    QString        key_;
    bool           enabled_  = false;
    bool           applying_ = false;
};

} // namespace lyra::ui
