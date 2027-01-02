#include "drivewatts.h"

#include <algorithm>
#include <cmath>

namespace lyra::ui {

DriveWatts::DriveWatts(DriveWattsLinks links, QObject *parent)
    : QObject(parent), l_(std::move(links)) {
    soon_.setSingleShot(true);
    soon_.setInterval(0);
    connect(&soon_, &QTimer::timeout, this, &DriveWatts::refresh);
}

int DriveWatts::rawOfPct(int pct) {
    return std::clamp(int(std::lround(pct * 255.0 / 100.0)), 0, 255);
}

void DriveWatts::refresh() {
    std::array<double, 256> w{};
    bool on = l_.enabled();
    if (on) {
        const std::vector<double> v = l_.watts();
        on = v.size() == w.size();
        for (std::size_t i = 1; on && i < w.size(); ++i) w[i] = std::max(w[i - 1], v[i]);
        on = on && w[255] > 0.0;
    }
    if (!on) w = {};
    const double want = l_.top();
    const double top = want > 0.0 ? std::min(want, w[255]) : w[255];
    if (on == active_ && top == top_ && w == w_) return;
    active_ = on;
    top_ = top;
    w_ = w;
    ++rev_;
    emit changed();
}

double DriveWatts::ofRaw(int raw) const { return w_[std::size_t(std::clamp(raw, 0, 255))]; }

double DriveWatts::level(int at, bool pct) const { return pct ? ofPct(at) : ofRaw(at); }

int DriveWatts::nearest(double watts, bool pct) const {
    if (!(watts > 0.0)) return 0;
    const int end = pct ? 100 : 255;
    int i = 0;
    while (i < end && level(i, pct) < std::min(watts, w_[255])) ++i;
    return i > 0 && watts - level(i - 1, pct) < level(i, pct) - watts ? i - 1 : i;
}

int DriveWatts::stepped(int at, double watts, bool pct) const {
    const int end = pct ? 100 : 255;
    at = std::clamp(at, 0, end);
    const double now = level(at, pct);
    if (watts > 0.0) {
        if (now >= w_[255]) return at;          // no more power to be had
        return std::max(at + 1, nearest(now + watts, pct));
    }
    return std::max(0, std::min(at - 1, nearest(now + watts, pct)));
}

}  // namespace lyra::ui
