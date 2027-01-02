#include "dsp/Diversity.h"

#include "wdsp_native.h"

#include <cmath>

namespace lyra::dsp {

DivExt::~DivExt() {
    if (!open_ || !wdsp_ || !wdsp_->isLoaded())
        return;
    const WdspApi &api = wdsp_->api();
    if (running_ && api.SetEXTDIVRun)
        api.SetEXTDIVRun(0, 0);
    if (api.destroy_divEXT)
        api.destroy_divEXT(0);
    open_ = false;
    running_ = false;
}

bool DivExt::ensure(WdspNative *wdsp) {
    if (open_)
        return true;
    if (!wdsp || !wdsp->isLoaded())
        return false;
    const WdspApi &api = wdsp->api();
    if (!api.create_divEXT || !api.xdivEXT || !api.SetEXTDIVOutput ||
        !api.SetEXTDIVRotate || !api.SetEXTDIVRun)
        return false;
    api.create_divEXT(0, 0, 2, 128);
    wdsp_ = wdsp;
    open_ = true;
    running_ = false;
    api.SetEXTDIVOutput(0, 2);
    applyRotate();
    // Manual until AutoNull 0 exists and runs, so this is safe to tie now.
    if (api.SetEXTDIVAutoNull)
        api.SetEXTDIVAutoNull(0, 0);
    return true;
}

void DivExt::setMix(double gainDb, double phaseDeg) {
    if (gainDb == gainDb_ && phaseDeg == phaseDeg_)
        return;
    gainDb_ = gainDb;
    phaseDeg_ = phaseDeg;
    applyRotate();
}

void DivExt::applyRotate() {
    const double amp = std::pow(10.0, gainDb_ / 20.0);
    const double th = phaseDeg_ * 0.017453292519943295;
    irot_[0] = 1.0;
    qrot_[0] = 0.0;
    irot_[1] = amp * std::cos(th);
    qrot_[1] = amp * std::sin(th);
    if (open_ && wdsp_ && wdsp_->isLoaded() && wdsp_->api().SetEXTDIVRotate)
        wdsp_->api().SetEXTDIVRotate(0, 2, irot_, qrot_);
}

void DivExt::setRunning(bool on) {
    if (!open_ || !wdsp_ || !wdsp_->isLoaded())
        return;
    if (on == running_)
        return;
    const WdspApi &api = wdsp_->api();
    if (on) {
        api.SetEXTDIVOutput(0, 2);
        api.SetEXTDIVRotate(0, 2, irot_, qrot_);
        api.SetEXTDIVRun(0, 1);
    } else {
        api.SetEXTDIVRun(0, 0);
    }
    running_ = on;
}

bool DivExt::process(int n, double *s0, double *s1, double *out) {
    if (!running_ || !wdsp_ || !s0 || !s1 || !out || n <= 0)
        return false;
    double *in[2] = {s0, s1};
    wdsp_->api().xdivEXT(0, n, in, out);
    return true;
}

bool AutoNull::available(const WdspNative *wdsp) {
    return wdsp && wdsp->isLoaded() && wdsp->api().SetEXTDIVAutoNull;
}

void AutoNull::apply(WdspNative *wdsp, const Config &c) {
    if (!available(wdsp) || c.rate <= 0)
        return;
    const WdspApi &api = wdsp->api();
    if (!open_) {
        if (!c.on)
            return;
        api.create_anullEXT(0, 0, 2, 0, c.rate);
        wdsp_ = wdsp;
        open_ = true;
        cur_ = Config{};
        cur_.rate = c.rate;
        api.SetEXTANULLPassband(0, c.lo + c.shift, c.hi + c.shift);
        api.SetEXTANULLShift(0, c.shift);
        cur_.lo = c.lo;
        cur_.hi = c.hi;
        cur_.shift = c.shift;
        // The combiner forgets the tie if it was rebuilt while we were gone.
        api.SetEXTDIVAutoNull(0, 0);
    }
    // Stopping first: the IQ thread then never waits for a rebuild below.
    const bool rebuild = c.rate != cur_.rate ||
        (c.mode == 2) != (cur_.mode == 2) ||
        (c.mode == 2 && c.nnrSlot != cur_.nnrSlot);
    if (cur_.on && (!c.on || rebuild)) {
        api.SetEXTANULLRun(0, 0);
        cur_.on = false;
    }
    if (!c.on)
        return;
    if (c.rate != cur_.rate)
        api.SetEXTANULLSamplerate(0, c.rate);
    if (c.lo != cur_.lo || c.hi != cur_.hi || c.shift != cur_.shift) {
        api.SetEXTANULLPassband(0, c.lo + c.shift, c.hi + c.shift);
        api.SetEXTANULLShift(0, c.shift);
    }
    if (c.nnrSlot != cur_.nnrSlot)
        api.SetEXTANULLNNRModel(0, c.nnrSlot);   // refused slot: keeps its model
    if (c.mode != cur_.mode)
        api.SetEXTANULLMode(0, c.mode);
    if (c.hold != cur_.hold)
        api.SetEXTANULLHold(0, c.hold ? 1 : 0);
    if (!cur_.on)
        api.SetEXTANULLRun(0, 1);
    cur_ = c;
}

void AutoNull::acquire() {
    if (open_ && cur_.on)
        wdsp_->api().SetEXTANULLAcquire(0);
}

void AutoNull::restart() {
    if (open_)
        wdsp_->api().flush_anullEXT(0);
}

AutoNull::Status AutoNull::status() const {
    Status st;
    if (!open_ || !cur_.on)
        return st;
    double info[16]{}, iw[8]{}, qw[8]{};
    wdsp_->api().GetEXTANULLInfo(0, info);
    wdsp_->api().GetEXTANULLWeights(0, iw, qw);
    st.state = static_cast<int>(info[0]);
    // Just started: nothing measured yet.
    if (st.state == Off)
        st.state = cur_.mode == 1 ? Unacquired : Acquiring;
    st.filterDb = info[4];
    const double mag = std::hypot(iw[1], qw[1]);
    st.usable = mag > 1e-6;
    if (st.usable) {
        st.gainDb = 20.0 * std::log10(mag);
        st.phaseDeg = std::atan2(qw[1], iw[1]) * 57.295779513082321;
    }
    return st;
}

void AutoNull::shutdown() {
    if (!open_)
        return;
    open_ = false;
    cur_ = Config{};
    if (!wdsp_ || !wdsp_->isLoaded())
        return;
    // Untie first: that waits out any block being mixed, so nothing is
    // still inside the nuller when it goes away.
    wdsp_->api().SetEXTDIVAutoNull(0, -1);
    wdsp_->api().destroy_anullEXT(0);
}

} // namespace lyra::dsp
