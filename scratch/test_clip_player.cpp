// Lyra-cpp — unit test for the voice-keyer injector core (#89 Stage A).
// ClipRecorderPlayer: fill-block streaming, gain, OTA keying, keyup-on-end,
// silence drain, stop() abort, own-key discipline, Review (no-MOX).
//
// Qt-free / DSP-free by design.  Build + run:
//   cmake --build build --target test_clip_player
//   build/test_clip_player.exe

#include "tx/ClipRecorderPlayer.h"

#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>

using lyra::tx::ClipRecorderPlayer;

static int g_fail = 0;
#define CHECK(cond, msg)                                                        \
    do {                                                                        \
        if (!(cond)) { std::printf("  FAIL: %s\n", msg); ++g_fail; }            \
        else         { std::printf("  ok  : %s\n", msg); }                      \
    } while (0)

static std::shared_ptr<std::vector<float>> ramp(int n) {
    auto v = std::make_shared<std::vector<float>>(n);
    for (int i = 0; i < n; ++i) (*v)[i] = 0.01f * static_cast<float>(i + 1);  // 0.01,0.02,...
    return v;
}

int main() {
    std::printf("== ClipRecorderPlayer (voice-keyer injector core) ==\n");

    // ── 1. OTA playback: gain, sample order, Q=0, keydown-once ──
    {
        ClipRecorderPlayer p;
        std::vector<bool> keys;
        p.setKeyFn([&](bool on) { keys.push_back(on); });
        auto clip = ramp(25);
        ClipRecorderPlayer::PlayOptions o; o.ota = true; o.gainLin = 2.0;
        CHECK(p.play(clip, o), "play(OTA) accepted");
        CHECK(keys.size() == 1 && keys[0] == true, "keydown asserted once at play");
        CHECK(p.keyed() && p.playing(), "keyed + playing after play");

        double buf[2 * 10];
        bool r1 = p.fillBlock(10, buf);
        CHECK(r1, "block1 active");
        CHECK(std::fabs(buf[0] - 0.02) < 1e-6 && buf[1] == 0.0, "sample0 = clip0*gain, Q=0");
        CHECK(std::fabs(buf[2 * 9] - 0.20) < 1e-6, "sample9 = clip9*gain");

        bool r2 = p.fillBlock(10, buf);                 // pos 10..19
        CHECK(r2 && std::fabs(buf[0] - 0.22) < 1e-6, "block2 continues");

        bool r3 = p.fillBlock(10, buf);                 // pos 20..24 then exhaust
        CHECK(r3, "block3 (exhaust) still active (draining)");
        CHECK(std::fabs(buf[2 * 4] - 0.50) < 1e-6, "last real sample (clip24*gain)");
        CHECK(buf[2 * 5] == 0.0 && buf[2 * 9] == 0.0, "block3 remainder silenced");
        CHECK(keys.size() == 2 && keys[1] == false, "keyup requested once at clip end");
        CHECK(!p.keyed(), "no longer holds key after keyup");

        // Drain the post-clip silence tail to Idle (correctly-sized buffer).
        std::vector<double> big(2 * ClipRecorderPlayer::kDrainTailSamples, -1.0);
        while (p.playing()) p.fillBlock(ClipRecorderPlayer::kDrainTailSamples, big.data());
        CHECK(!p.playing(), "idle after drain completes");
        CHECK(keys.size() == 2, "no extra key events during/after drain");
    }

    // ── 2. stop() aborts + releases the key ──
    {
        ClipRecorderPlayer p;
        std::vector<bool> keys;
        p.setKeyFn([&](bool on) { keys.push_back(on); });
        ClipRecorderPlayer::PlayOptions o; o.ota = true;
        p.play(ramp(1000), o);
        double buf[2 * 10];
        p.fillBlock(10, buf);
        p.stop();
        CHECK(!p.playing(), "stop() → idle");
        CHECK(keys.size() == 2 && keys[1] == false, "stop() released our key");
        p.stop();  // idempotent
        CHECK(keys.size() == 2, "second stop() is a no-op");
    }

    // ── 3. Own-key discipline: blocked → play refused, no key ──
    {
        ClipRecorderPlayer p;
        std::vector<bool> keys;
        bool blocked = true;
        p.setKeyFn([&](bool on) { keys.push_back(on); });
        p.setBlockedFn([&]() { return blocked; });
        ClipRecorderPlayer::PlayOptions o; o.ota = true;
        CHECK(!p.play(ramp(50), o), "play refused while a manual key owns TX");
        CHECK(keys.empty(), "no key asserted when blocked");

        // Now allow, play, then block mid-clip → fillBlock aborts w/o keyup.
        blocked = false;
        CHECK(p.play(ramp(1000), o), "play accepted once unblocked");
        double buf[2 * 10];
        p.fillBlock(10, buf);
        blocked = true;                                  // manual key grabs TX mid-clip
        bool r = p.fillBlock(10, buf);
        CHECK(!r && !p.playing(), "fillBlock aborts when a higher-priority source grabs the key");
        CHECK(keys.size() == 1 && keys[0] == true, "abort did NOT toggle the key (manual source owns it)");
    }

    // ── 4. Review (no OTA): fills audio but never keys ──
    {
        ClipRecorderPlayer p;
        std::vector<bool> keys;
        p.setKeyFn([&](bool on) { keys.push_back(on); });
        ClipRecorderPlayer::PlayOptions o; o.ota = false; o.gainLin = 1.0;
        CHECK(p.play(ramp(20), o), "play(Review) accepted");
        CHECK(keys.empty() && !p.keyed(), "Review never asserts the key");
        double buf[2 * 10];
        bool r = p.fillBlock(10, buf);
        CHECK(r && std::fabs(buf[0] - 0.01) < 1e-6, "Review still fills clip audio (for monitor)");
        p.stop();
        CHECK(keys.empty(), "stop() after Review keys nothing (nothing to release)");
    }

    // ── 5. Guards: double-play + null/empty clip ──
    {
        ClipRecorderPlayer p;
        ClipRecorderPlayer::PlayOptions o; o.ota = false;
        CHECK(!p.play(nullptr, o), "null clip refused");
        CHECK(!p.play(std::make_shared<std::vector<float>>(), o), "empty clip refused");
        CHECK(p.play(ramp(1000), o), "first play accepted");
        CHECK(!p.play(ramp(10), o), "second play refused while playing");
        p.stop();
    }

    // -- 6. With an on-air probe: wait, lead-in, tail, no live mic at the end --
    {
        ClipRecorderPlayer p; std::vector<bool> keys; bool air = false;
        p.setKeyFn([&](bool on) { keys.push_back(on); });
        p.setOnAirFn([&] { return air; });
        ClipRecorderPlayer::PlayOptions o; o.leadSamples = 20; o.tailSamples = 30;
        double b[2 * 10];
        CHECK(p.play(ramp(10), o), "play accepted");
        CHECK(p.fillBlock(10, b) && b[0] == 0.0 && p.progress() == 0.0, "silent until on the air");
        air = true;
        p.fillBlock(10, b); CHECK(b[0] == 0.0, "lead-in 1 silent");
        p.fillBlock(10, b); CHECK(b[0] == 0.0, "lead-in 2 silent");
        p.fillBlock(10, b); CHECK(std::fabs(b[0] - 0.01) < 1e-6 && std::fabs(b[18] - 0.10) < 1e-6, "whole clip after the lead-in");
        CHECK(keys.size() == 1, "still keyed after the last sample");
        for (int i = 0; i < 3; ++i) p.fillBlock(10, b);
        CHECK(keys.size() == 2 && !keys[1], "unkeyed after the tail");
        std::vector<double> big(2 * 4800);
        for (int i = 0; i < 3; ++i) { big.assign(big.size(), 9.0); CHECK(p.fillBlock(4800, big.data()) && big[0] == 0.0, "silence, not the mic, until receive"); }
        air = false; p.fillBlock(4800, big.data());
        CHECK(!p.playing(), "idle once in receive");
    }
    // -- 7. Never comes on the air: gives up and unkeys --
    {
        ClipRecorderPlayer p; std::vector<bool> keys;
        p.setKeyFn([&](bool on) { keys.push_back(on); }); p.setOnAirFn([] { return false; });
        p.play(ramp(10), {}); std::vector<double> b(2 * 4800); int n = 0;
        while (p.playing() && n < 100) { p.fillBlock(4800, b.data()); ++n; }
        CHECK(n > 15 && n < 25, "gives up after about 2 s"); CHECK(keys.size() == 2 && !keys[1], "and unkeys");
    }
    // -- 8. Transmit dropped by something else: the clip ends --
    {
        ClipRecorderPlayer p; std::vector<bool> keys; bool air = true;
        p.setKeyFn([&](bool on) { keys.push_back(on); }); p.setOnAirFn([&] { return air; });
        p.play(ramp(1000), {}); double b[20]; p.fillBlock(10, b); air = false;
        CHECK(!p.fillBlock(10, b) && b[0] == 0.0 && !p.playing(), "clip ends with the transmission");
        CHECK(keys.size() == 2 && !keys[1], "key intent released too");
    }
    // -- 9. Stop while on the air: silence until receive; second stop is final --
    {
        ClipRecorderPlayer p; bool air = true; int ups = 0;
        p.setKeyFn([&](bool on) { ups += !on; }); p.setOnAirFn([&] { return air; });
        p.play(ramp(1000), {}); double b[20]; p.fillBlock(10, b); p.stop();
        CHECK(ups == 1 && p.playing(), "unkeyed, still guarding");
        CHECK(p.fillBlock(10, b) && b[0] == 0.0, "silence while unkeying");
        p.stop(); CHECK(!p.playing() && ups == 1, "second stop goes idle, no extra key");
    }

    std::printf(g_fail ? "\nRESULT: %d CHECK(S) FAILED\n" : "\nRESULT: ALL CHECKS PASSED\n", g_fail);
    return g_fail ? 1 : 0;
}
