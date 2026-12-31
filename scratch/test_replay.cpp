// Instant replay (src/dsp/InstantReplay.h): what is heard, block by block.
// Each received frame carries its own number, so the output says exactly
// which moment is being played.
#include "dsp/InstantReplay.h"

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <thread>

using lyra::dsp::InstantReplay;

static int fails = 0;
#define CHECK(c) do { if (!(c)) { ++fails; \
    std::printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static constexpr int R = 48000, N = 1024;

struct Bench {
    InstantReplay r;
    std::vector<double> in = std::vector<double>(2 * N);
    long long t = 0;            // frames received so far (never TX)
    bool inputTouched = false;
    double first = 0, last = 0, lastR = 0;
    bool live = true;
    Bench() { r.enable(R); }
    void block(bool tx = false) {
        for (int f = 0; f < N; ++f) {
            in[2 * f]     = tx ? -5.0 : double(t + f + 1);
            in[2 * f + 1] = tx ? -5.0 : -double(t + f + 1);
        }
        const auto copy = in;
        const double *o = r.process(in.data(), N, tx);
        if (copy != in) inputTouched = true;
        live = (o == in.data());
        first = o[0]; last = o[2 * (N - 1)]; lastR = o[2 * (N - 1) + 1];
        if (!tx) t += N;
    }
    void run(double sec) { for (long long i = 0; i < (long long)(sec * R / N); ++i) block(); }
    // Seconds behind live at the end of the last block.
    double behind() const { return (double(t) - last) / R; }
};
static bool near(double a, double b) { return std::fabs(a - b) < 0.05; }

int main() {
    {   // Not enabled: passes straight through.
        InstantReplay r; double a[4] = {1, 2, 3, 4};
        r.press();
        CHECK(r.process(a, 2, false) == a);
    }
    {   // Live audio is untouched until a press, and channels keep apart.
        Bench b; b.run(100);
        CHECK(b.live); CHECK(b.r.backSec() == 0);
        b.r.press(); b.block();
        CHECK(!b.live); CHECK(near(b.behind(), 15)); CHECK(b.r.backSec() == 15);
        CHECK(b.first == 0.0);              // fades in, no click
        CHECK(b.lastR == -b.last);
        // Stays the same distance behind, then ends where it was pressed.
        b.run(10); CHECK(near(b.behind(), 15));
        b.run(4.8); CHECK(b.r.backSec() == 15);
        b.run(0.4); CHECK(b.r.backSec() == 0); CHECK(b.live);
        CHECK(b.last == double(b.t));
        CHECK(!b.inputTouched);
    }
    {   // Presses add up from the same point, to a minute at most.
        Bench b; b.run(100);
        const double at = double(b.t) / R;
        for (int i = 1; i <= 6; ++i) {
            b.r.press(); b.block();
            const int want = i < 4 ? 15 * i : 60;
            CHECK(b.r.backSec() == want);
            CHECK(near(b.last / R, at - want));
            b.run(2);
        }
        // Played to the end: a whole minute, nothing overwritten on the way.
        b.run(57.8); CHECK(b.r.backSec() == 60); CHECK(std::fabs(b.last / R - (at - 0.18)) < 0.05);
        b.run(0.5);  CHECK(b.r.backSec() == 0);  CHECK(b.live);
    }
    {   // Several presses inside one block count.
        Bench b; b.run(100);
        b.r.press(); b.r.press(); b.block(); CHECK(b.r.backSec() == 30);
    }
    {   // Just after Start there is less than asked for, or nothing.
        Bench b; b.r.press(); b.block(); CHECK(b.r.backSec() == 0);
        b.run(5);
        b.r.press(); b.block();
        CHECK(b.r.backSec() >= 5 && b.r.backSec() <= 6); CHECK(b.last >= 0 && b.last <= N);
    }
    {   // Stop.
        Bench b; b.run(100); b.r.press(); b.run(1);
        b.r.stop(); CHECK(b.r.backSec() == 0);   // at once, before any audio
        b.block(); b.block(); CHECK(b.live); CHECK(b.last == double(b.t));
        b.r.press(); b.block(); CHECK(b.r.backSec() == 15);   // and works again
    }
    {   // Receive audio keeps coming while keyed (HL2): ends, and is not kept.
        Bench b; b.run(100); b.r.press(); b.run(1);
        for (int i = 0; i < 500; ++i) { b.block(true); CHECK(b.live); }
        CHECK(b.r.backSec() == 0);
        b.block(); CHECK(b.live);                // does not resume
        b.r.press(); b.block();
        CHECK(near(b.behind(), 15));             // 15 s of receiving
        b.run(14.9); CHECK(b.last > 0);          // no transmit audio in it
    }
    {   // No receive audio at all while keyed (Protocol 2): stop() alone.
        Bench b; b.run(100); b.r.press(); b.run(1);
        b.r.stop();                              // key down, then silence
        CHECK(b.r.backSec() == 0);
        b.block(); b.block(); CHECK(b.live); CHECK(b.last == double(b.t));
        // A press just before key-down is dropped too.
        b.r.press(); b.r.stop(); b.block(); CHECK(b.r.backSec() == 0);
    }
    {   // Copy for saving: the newest audio, in order, up to two minutes.
        InstantReplay off; CHECK(off.copyMono(120).empty());
        Bench b; CHECK(b.r.copyMono(120).empty());
        // Mono of the test signal is 0 (right = -left), so feed right = 0.
        std::vector<double> in(2 * N);
        long long t = 0;
        auto feed = [&](double af) {
            for (int f = 0; f < N; ++f, ++t) {
                in[2 * f] = 2.0 * double(t % 100000) * af; in[2 * f + 1] = 0.0;
            }
            b.r.process(in.data(), N, false, af);
        };
        for (int i = 0; i < 10; ++i) feed(1.0);
        CHECK(b.r.copyMono(120).size() == 10u * N);     // only what there is
        // The AF gain is turned up part way: the copy keeps one level.
        for (int i = 0; i < 9000; ++i) feed(i < 6500 ? 0.25 : 8.0);
        const auto m = b.r.copyMono(120);
        CHECK(m.size() == 119u * R);
        const long long t0 = t - (long long)m.size();
        int bad = 0;
        for (size_t i = 0; i < m.size(); ++i)
            if (std::fabs(m[i] - double((t0 + (long long)i) % 100000)) > 0.02) ++bad;
        CHECK(bad == 0);
        CHECK(b.r.copyMono(5).size() == 5u * R);
        b.r.process(in.data(), N, true);                 // transmit: not kept
        CHECK(b.r.copyMono(120) == m);
    }
    {   // Copying while the audio thread keeps writing.
        InstantReplay r; r.enable(R);
        std::atomic<bool> run{true};
        std::atomic<long long> fed{0};
        std::thread w([&] {
            std::vector<double> in(2 * N); long long t = 0;
            while (run) {
                for (int f = 0; f < N; ++f, ++t)
                    in[2 * f] = in[2 * f + 1] = double(t % 1000);
                r.process(in.data(), N, false); fed = t;
                // About 20 times faster than the radio.
                std::this_thread::sleep_for(std::chrono::microseconds(500));
            }
        });
        while (fed < 130LL * R)
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
        int bad = 0;
        for (int k = 0; k < 20; ++k) {
            const auto m = r.copyMono(120);
            CHECK(m.size() > 100u * R);
            for (size_t i = 1; i < m.size(); ++i)
                if (m[i] != (m[i - 1] == 999.0f ? 0.0f : m[i - 1] + 1.0f)) ++bad;
        }
        run = false; w.join();
        CHECK(bad == 0);
    }
    {   // Long session: the store has wrapped many times.
        Bench b; b.run(1000);
        for (int i = 0; i < 4; ++i) b.r.press();
        b.block(); CHECK(near(b.behind(), 60));
    }
    {   // Switched off: nothing kept, live audio untouched; on again: starts afresh.
        Bench b; b.run(40); b.r.press(); b.block(); CHECK(!b.live);
        b.r.stop(); b.r.disable();
        CHECK(!b.r.enabled()); CHECK(b.r.backSec() == 0); CHECK(b.r.copyMono(120).empty());
        b.r.press(); b.run(2); CHECK(b.live); CHECK(b.r.copyMono(120).empty());
        b.r.disable();                                  // twice is harmless
        b.r.enable(R); CHECK(b.r.backSec() == 0); b.block(); CHECK(b.live);
        b.run(20); b.r.press(); b.block(); CHECK(near(b.behind(), 15));
        CHECK(b.r.copyMono(120).size() < 22u * R);
    }
    {   // Switched on and off again and again while audio runs.
        InstantReplay r; r.enable(R);
        std::atomic<bool> go{true}; std::atomic<long long> blocks{0}; std::atomic<int> bad{0};
        std::thread w([&] {
            std::vector<double> in(2 * N, 0.25);
            while (go) {
                const double *o = r.process(in.data(), N, false);
                for (int i = 0; i < 2 * N; ++i) if (o[i] < 0.0 || o[i] > 0.25) { ++bad; break; }
                ++blocks;
            }
        });
        for (int i = 0; i < 150; ++i) {
            r.press(); std::this_thread::sleep_for(std::chrono::milliseconds(1));
            r.disable(); std::this_thread::sleep_for(std::chrono::microseconds(300));
            r.enable(R);
        }
        go = false; w.join();
        CHECK(bad == 0); CHECK(blocks > 1000);
    }
    std::printf(fails ? "%d FAILED\n" : "ALL PASS\n", fails);
    return fails ? 1 : 0;
}
