#include "tx/PowerRun.h"

#include "tx/SwrSweep.h"      // swrFrom

#include <algorithm>
#include <cmath>

namespace lyra::tx {

double wattsAt(const std::vector<PowerPoint> &curve, double part) {
    if (curve.empty() || !(part > 0.0)) return 0.0;
    double x0 = 0.0, y0 = 0.0;
    for (const PowerPoint &p : curve) {
        if (part <= p.part)
            return p.part > x0 ? y0 + (p.watts - y0) * (part - x0) / (p.part - x0) : p.watts;
        x0 = p.part;
        y0 = p.watts;
    }
    return y0;
}

PowerRun::PowerRun(QObject *parent) : QObject(parent) {
    timer_.setInterval(kTickMs);
    timer_.setTimerType(Qt::PreciseTimer);
    connect(&timer_, &QTimer::timeout, this, &PowerRun::tick);
}

std::vector<int> PowerRun::steps(const std::function<double(int)> &part, bool coarse) {
    std::vector<int> want, out;
    if (coarse) {
        int was = 0;
        for (int r = 1; r <= 255; ++r) {
            const int top = int(std::lround(255.0 * part(r))) >> 4;
            if (top != was) { want.push_back(r - 1); want.push_back(r); }
            was = top;
        }
        want.push_back(255);
    } else {
        for (int pct : {2, 4, 6, 8, 10, 12, 14, 17, 20, 24, 28, 32, 36, 40, 45, 50, 60, 70, 85, 100})
            want.push_back(int(std::lround(pct * 2.55)));
    }
    double last = 0.0;
    for (int r : want) {
        const double x = part(r);
        if (x <= last) continue;            // the same power again
        out.push_back(r);
        last = x;
        if (x >= 1.0) break;                // full already (PA Gain over 100)
    }
    return out;
}

QString PowerRun::start() {
    if (running()) return tr("It is already measuring.");
    const QString no = radio_.refuse ? radio_.refuse() : tr("There is no radio.");
    if (!no.isEmpty()) return no;
    raw_ = steps(radio_.part, radio_.coarse());
    if (raw_.size() < 3) return tr("PA Gain is too low on this band to measure.");
    pts_.clear();
    note_.clear();
    badSwr_ = 0;

    // The lowest drive is in place before the key goes down.
    state_ = State::Keying;
    ownKey_ = true;
    radio_.carrier(true);
    moveTo(0);
    radio_.key(true);
    ownKey_ = false;
    if (state_ != State::Keying) return note_;
    if (!radio_.wanted()) {
        radio_.carrier(false);
        state_ = State::Idle;
        return tr("The radio refused to transmit.");
    }
    since_.start();
    total_.start();
    timer_.start();
    return {};
}

void PowerRun::stop(const QString &why) {
    if (state_ == State::Keying || state_ == State::Running) end(why, false, true);
}

void PowerRun::keyedByOther() {
    if (ownKey_ || (state_ != State::Keying && state_ != State::Running)) return;
    end(tr("Stopped: you keyed the radio."), false, false);
}

void PowerRun::moveTo(int i) {
    cur_ = i;
    got_.clear();
    radio_.drive(raw_[std::size_t(i)]);
    since_.start();
}

void PowerRun::tick() {
    if (state_ == State::Unkeying) {
        if (radio_.onAir() && since_.elapsed() < 3000) return;
        timer_.stop();
        radio_.carrier(false);
        state_ = State::Idle;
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
            moveTo(0);
        } else if (since_.elapsed() > kKeyWaitMs) {
            end(tr("The radio did not go on the air."), false, true);
        }
        return;
    }
    if (!radio_.onAir()) { end(tr("Stopped: the transmission ended."), false, true); return; }
    // Only now: until the key is down this can still be an earlier trip.
    if (!cut.isEmpty()) { end(tr("SWR protection stopped it (%1).").arg(cut), false, true); return; }
    if (total_.elapsed() > kLongestMs) { end(tr("Stopped: it took too long."), false, true); return; }
    // The Tune slider was moved: put our drive back and begin this step again.
    if (radio_.drive(raw_[std::size_t(cur_)])) { got_.clear(); since_.start(); return; }

    const double f = radio_.fwdW();
    const double swr = SwrSweep::swrFrom(f, radio_.revW());
    badSwr_ = swr > kMaxSwr ? badSwr_ + 1 : 0;
    if (badSwr_ >= 3) {
        end(tr("Stopped: the SWR is %1:1. Is the dummy load connected?")
                .arg(swr, 0, 'f', 1), false, true);
        return;
    }
    if (since_.elapsed() < kSettleMs || !(f >= 0.0)) {
        if (since_.elapsed() > kPointMaxMs)
            end(tr("The radio does not report its power."), false, true);
        return;
    }
    got_.push_back(f);
    const int n = int(got_.size());
    if (n >= 5) {
        double lo = got_[n - 1], hi = lo, sum = 0.0;
        for (int i = n - 5; i < n; ++i) {
            lo = std::min(lo, got_[i]);
            hi = std::max(hi, got_[i]);
            sum += got_[i] / 5.0;
        }
        if (hi - lo <= 0.02 * sum + 0.02) { accept(sum); return; }
    }
    if (since_.elapsed() < kPointMaxMs) return;
    std::sort(got_.begin(), got_.end());        // never settled: middle value
    accept(got_[got_.size() / 2]);
}

void PowerRun::accept(double watts) {
    const int r = raw_[std::size_t(cur_)];
    const double part = radio_.part(r);
    if (part > 0.45 && watts < kFloorW) {
        end(tr("There is no power at half drive, so I stopped. Check the radio and "
               "the dummy load."), false, true);
        return;
    }
    pts_.push_back({r, part, watts});
    if (cur_ + 1 >= int(raw_.size())) { end(tr("Done."), true, true); return; }
    moveTo(cur_ + 1);
    emit progress();
}

void PowerRun::end(const QString &note, bool ok, bool unkey) {
    note_ = note;
    ok_ = ok;
    if (!unkey) {                       // somebody else holds the key now
        timer_.stop();
        state_ = State::Idle;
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

}  // namespace lyra::tx
