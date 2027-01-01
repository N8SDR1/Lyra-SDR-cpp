// Lyra — AGC remembered per band and mode.  See agcmemory.h.

#include "agcmemory.h"

#include <QSettings>

#include <utility>

namespace lyra::ui {

namespace {
const QString kEnabled = QStringLiteral("dsp/agcPerBandMode");
}

AgcMemory *AgcMemory::s_self = nullptr;

AgcMemory::AgcMemory(AgcMemoryLinks links, QObject *parent)
    : QObject(parent), l_(std::move(links)) {
    s_self = this;
    // A jump can pass through "new band, old mode" on its way.  Waiting for
    // the event loop keeps such a pair from being stored.
    firstStore_.setSingleShot(true);
    firstStore_.setInterval(0);
    connect(&firstStore_, &QTimer::timeout, this, [this]() {
        if (enabled_ && !key_.isEmpty() && l_.key() == key_) save();
    });
    enabled_ = QSettings().value(kEnabled, false).toBool();
    onPlaceChanged();
}

AgcMemory::~AgcMemory() {
    if (s_self == this) s_self = nullptr;
}

void AgcMemory::setEnabled(bool on) {
    if (on == enabled_) return;
    enabled_ = on;
    QSettings().setValue(kEnabled, on);
    key_.clear();
    firstStore_.stop();
    onPlaceChanged();
    emit enabledChanged();
}

void AgcMemory::onPlaceChanged() {
    if (!enabled_) return;
    const QString k = l_.key();
    if (k == key_) return;
    key_ = k;
    firstStore_.stop();
    if (!key_.isEmpty() && !recall()) firstStore_.start();
}

void AgcMemory::onAgcChanged() {
    if (!enabled_ || applying_) return;
    key_ = l_.key();
    if (key_.isEmpty()) return;
    firstStore_.stop();
    save();
}

void AgcMemory::save() {
    QSettings s;
    const bool autoOn = l_.autoOn();
    s.setValue(key_ + QStringLiteral("/speed"), l_.speed());
    s.setValue(key_ + QStringLiteral("/auto"), autoOn);
    if (!autoOn) s.setValue(key_ + QStringLiteral("/threshold"), l_.thresholdDb());
}

bool AgcMemory::recall() {
    const QSettings s;
    const QString speed = s.value(key_ + QStringLiteral("/speed")).toString();
    if (speed.isEmpty()) return false;
    applying_ = true;
    l_.setSpeed(speed);
    if (s.value(key_ + QStringLiteral("/auto"), false).toBool()) {
        l_.setAutoOn(true);
    } else {
        bool ok = false;
        const double db = s.value(key_ + QStringLiteral("/threshold")).toDouble(&ok);
        if (ok) l_.setThresholdDb(db);
        else    l_.setAutoOn(false);
    }
    applying_ = false;
    return true;
}

} // namespace lyra::ui
