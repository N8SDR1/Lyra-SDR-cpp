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
    s.setValue(key_ + QStringLiteral("/offset"), l_.offsetDb());
    if (!autoOn) s.setValue(key_ + QStringLiteral("/threshold"), l_.thresholdDb());
}

// Pairs stored by an earlier version have no offset.  They all used the one
// offset there was, so each gets that before any of them changes it.
void AgcMemory::fillOffsets() {
    QSettings s;
    s.beginGroup(key_.section(QLatin1Char('/'), 0, -3));
    for (const QString &band : s.childGroups()) {
        s.beginGroup(band);
        for (const QString &mode : s.childGroups()) {
            const QString k = mode + QStringLiteral("/offset");
            if (!s.contains(k)) s.setValue(k, l_.offsetDb());
        }
        s.endGroup();
    }
}

bool AgcMemory::recall() {
    const QSettings s;
    const QString speed = s.value(key_ + QStringLiteral("/speed")).toString();
    if (speed.isEmpty()) return false;
    if (!s.contains(key_ + QStringLiteral("/offset"))) fillOffsets();
    applying_ = true;
    bool offOk = false, thrOk = false;
    const double off = s.value(key_ + QStringLiteral("/offset")).toDouble(&offOk);
    const double thr = s.value(key_ + QStringLiteral("/threshold")).toDouble(&thrOk);
    if (offOk) l_.setOffsetDb(off);
    if (thrOk) l_.setManualThresholdDb(thr);
    l_.setSpeed(speed);
    if (s.value(key_ + QStringLiteral("/auto"), false).toBool()) {
        l_.setAutoOn(true);
    } else if (thrOk) {
        l_.setThresholdDb(thr);
    } else {
        l_.setAutoOn(false);
    }
    applying_ = false;
    return true;
}

} // namespace lyra::ui
