#include "tx/SwrSweep.h"

#include <algorithm>
#include <cmath>

namespace lyra::tx {

SwrSweep::SwrSweep(QObject *parent) : QObject(parent) {
    timer_.setInterval(kTickMs);
    timer_.setTimerType(Qt::PreciseTimer);
    connect(&timer_, &QTimer::timeout, this, &SwrSweep::tick);
}

double SwrSweep::swrFrom(double fwdW, double revW) {
    if (!(fwdW >= kFloorW)) return 0.0;             // also NaN
    if (!(revW > 0.0)) return 1.0;
    const double rho = std::min(0.98, std::sqrt(revW / fwdW));
    return (1.0 + rho) / (1.0 - rho);
}

QString SwrSweep::start(const Plan &plan) {
    if (running()) return tr("A sweep is already running.");
    if (plan.hz.size() < 3) return tr("There is nothing to sweep here.");
    const QString no = radio_.refuse ? radio_.refuse() : tr("There is no radio.");
    if (!no.isEmpty()) return no;

    plan_ = plan;
    pts_.clear();
    for (quint32 h : plan.hz) pts_.push_back({h, 0.0, 0.0});
    startAt_ = 0;
    for (int i = 1; i < int(pts_.size()); ++i)
        if (std::abs(double(pts_[i].hz) - plan.startHz)
            < std::abs(double(pts_[startAt_].hz) - plan.startHz)) startAt_ = i;
    dir_ = -1;
    over_ = blind_ = 0;
    cutLo_ = cutHi_ = false;
    note_.clear();

    // Power and frequency are in place before the key goes down.
    state_ = State::Keying;
    ownKey_ = true;
    radio_.carrier(true);
    radio_.power(plan_.powerPct);
    moveTo(startAt_);
    radio_.key(true);
    ownKey_ = false;
    if (state_ != State::Keying) return note_;
    if (!radio_.wanted()) {
        radio_.carrier(false);
        state_ = State::Idle;
        cur_ = -1;
        return tr("The radio refused to transmit.");
    }
    since_.start();
    total_.start();
    timer_.start();
    return {};
}

void SwrSweep::stop(const QString &why) {
    if (state_ == State::Keying || state_ == State::Running) end(why, false, true);
}

void SwrSweep::keyedByOther() {
    if (ownKey_ || (state_ != State::Keying && state_ != State::Running)) return;
    end(tr("Stopped: you keyed the radio."), false, false);
}

void SwrSweep::moveTo(int i) {
    cur_ = i;
    got_.clear();
    watts_ = 0.0;
    over_ = 0;
    radio_.txHz(pts_[std::size_t(i)].hz);
    radio_.power(plan_.powerPct);       // the Tune slider may have been moved
    since_.start();
}

void SwrSweep::tick() {
    if (state_ == State::Unkeying) {
        if (radio_.onAir() && since_.elapsed() < 3000) return;
        timer_.stop();
        radio_.carrier(false);          // also gives the dial's frequency back
        state_ = State::Idle;
        cur_ = -1;
        emit finished(note_, ok_);
        return;
    }
    const QString cut = radio_.protection();
    if (!radio_.wanted()) {
        end(cut.isEmpty() ? tr("Stopped: the transmission ended.")
                          : tr("SWR protection stopped it (%1).").arg(cut), false, true);
        return;
    }
    if (state_ == State::Keying) {
        if (radio_.onAir()) {
            state_ = State::Running;
            moveTo(startAt_);
        } else if (since_.elapsed() > kKeyWaitMs) {
            end(tr("The radio did not go on the air."), false, true);
        }
        return;
    }
    if (!radio_.onAir()) { end(tr("Stopped: the transmission ended."), false, true); return; }
    // Protection set to fold the power: the readings would no longer compare.
    if (!cut.isEmpty()) { end(tr("SWR protection stopped it (%1).").arg(cut), false, true); return; }
    if (total_.elapsed() > kLongestMs) { end(tr("Stopped: it took too long."), false, true); return; }
    if (since_.elapsed() < kSettleMs) return;

    const double f = radio_.fwdW();
    const double s = swrFrom(f, radio_.revW());
    if (s > 0.0) {
        got_.push_back(s);
        watts_ = f;
        over_ = s >= plan_.stopSwr ? over_ + 1 : 0;
        if (over_ >= 2) { accept(s); return; }          // do not linger here
    }
    const int n = int(got_.size());
    if (n >= 4) {
        double lo = got_[n - 1], hi = lo, sum = 0.0;
        for (int i = n - 4; i < n; ++i) {
            lo = std::min(lo, got_[i]);
            hi = std::max(hi, got_[i]);
            sum += got_[i] / 4.0;
        }
        if (hi - lo <= 0.03 * sum) { accept(sum); return; }
    }
    if (since_.elapsed() < kPointMaxMs) return;
    if (n >= 4) {                                       // never settled: middle value
        std::vector<double> v(got_.end() - std::min(n, 12), got_.end());
        std::sort(v.begin(), v.end());
        accept(v[v.size() / 2]);
        return;
    }
    if (++blind_ >= 3) {
        end(tr("There is too little power to read the SWR. Raise the power a "
               "little and try again."), false, true);
        return;
    }
    next(false);
}

void SwrSweep::accept(double swr) {
    SweepPoint &p = pts_[std::size_t(cur_)];
    p.swr = swr;
    p.watts = watts_;
    blind_ = 0;
    next(swr >= plan_.stopSwr);
}

void SwrSweep::next(bool overLimit) {
    if (overLimit && cur_ == startAt_) {
        end(tr("Stopped at the start: the SWR at %1 MHz is %2:1, and it is set "
               "to stop at %3:1.")
                .arg(pts_[std::size_t(cur_)].hz / 1e6, 0, 'f', 3)
                .arg(pts_[std::size_t(cur_)].swr, 0, 'f', 1)
                .arg(plan_.stopSwr, 0, 'f', 1), false, true);
        return;
    }
    if (overLimit) (dir_ < 0 ? cutLo_ : cutHi_) = true;
    int to = cur_ + dir_;
    if (dir_ < 0 && (overLimit || to < 0)) {
        dir_ = 1;
        to = startAt_ + 1;
        overLimit = false;
    }
    if (overLimit || to >= int(pts_.size())) {
        end(cutLo_ && cutHi_ ? tr("Done. It stopped on both sides at your SWR limit.")
            : cutLo_ ? tr("Done. It stopped at your SWR limit on the low side.")
            : cutHi_ ? tr("Done. It stopped at your SWR limit on the high side.")
                     : tr("Done."), true, true);
        return;
    }
    moveTo(to);
    emit progress();
}

void SwrSweep::end(const QString &note, bool ok, bool unkey) {
    note_ = note;
    ok_ = ok;
    if (!unkey) {                       // somebody else holds the key now
        timer_.stop();
        state_ = State::Idle;
        cur_ = -1;
        radio_.carrier(false);
        emit finished(note_, ok_);
        return;
    }
    state_ = State::Unkeying;
    since_.start();
    if (!timer_.isActive()) timer_.start();
    radio_.key(false);
    emit progress();
}

int SwrSweep::best(const std::vector<SweepPoint> &p) {
    int b = -1;
    for (int i = 0; i < int(p.size()); ++i)
        if (p[i].swr > 0.0 && (b < 0 || p[i].swr < p[b].swr)) b = i;
    return b;
}

bool SwrSweep::width(const std::vector<SweepPoint> &p, double limit, double *loHz,
                     double *hiHz, bool *openLo, bool *openHi) {
    const int b = best(p);
    if (b < 0 || p[b].swr > limit) return false;
    auto walk = [&](int dir, bool *open) {
        int at = b;
        for (int i = b + dir; i >= 0 && i < int(p.size()); i += dir) {
            if (p[i].swr <= 0.0) continue;
            if (p[i].swr > limit) {             // between these two steps
                *open = false;
                const double t = (limit - p[at].swr) / (p[i].swr - p[at].swr);
                return p[at].hz + t * (double(p[i].hz) - p[at].hz);
            }
            at = i;
        }
        *open = true;
        return double(p[at].hz);
    };
    *loHz = walk(-1, openLo);
    *hiHz = walk(1, openHi);
    return true;
}

}  // namespace lyra::tx
