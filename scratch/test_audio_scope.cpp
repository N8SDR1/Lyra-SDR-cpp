// Audio Scope: every number it shows, the feed, and the panel.  No radio.
#include <QAction>
#include <QApplication>
#include <QElapsedTimer>
#include <QMenu>
#include <QMouseEvent>
#include <QSettings>
#include <QTemporaryDir>
#include <QToolButton>
#include <QWheelEvent>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <random>
#include <thread>
#include "audioscopepanel.h"
using lyra::dsp::AudioScopeAnalysis; using lyra::dsp::AudioScopeFeed; using lyra::ui::AudioScopePanel;
static int g_fail = 0;
#define CHECK(x) do { const bool ok = (x); std::printf("%s %s\n", ok ? "ok   " : "FAIL ", #x); if (!ok) ++g_fail; } while (0)
static constexpr double kPi = 3.14159265358979323846;
static std::vector<float> tones(int n, std::vector<std::pair<double, double>> t) {
    std::vector<float> v(n);
    for (int i = 0; i < n; ++i) { double s = 0; for (auto &p : t) s += std::pow(10, p.second / 20) * std::sin(2 * kPi * p.first * i / 48000 + 0.3); v[i] = float(s); }
    return v;
}
int main(int argc, char **argv) {
    if (qEnvironmentVariableIsSet("QT_QPA_PLATFORM_PLUGIN_PATH")) qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    QTemporaryDir td; QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, td.path());
    app.setOrganizationName("t"); app.setApplicationName("t");
    using A = AudioScopeAnalysis;
    {   // strongest tone and its level
        for (double hz : {150.0, 603.7, 1000.0, 2741.3}) {
            A a; a.update(tones(A::kFft, {{hz, -20}}), 0, 0); const auto t = a.strongest(48000);
            std::printf("      %.1f Hz read as %.1f, %.2f dBFS\n", hz, t.hz, t.db);
            CHECK(std::fabs(t.hz - hz) < 1.5 && std::fabs(t.db + 20) < 0.5);
        }
        A a; a.update(std::vector<float>(A::kFft, 0.0f), 0, 0); CHECK(a.strongest(48000).hz == 0.0);
        double lo, hi; CHECK(!a.reach(48000, 40, &lo, &hi));
    }
    {   // levels
        double p, r; A::levels(tones(48000, {{1000, -6}}), &p, &r);
        CHECK(std::fabs(p + 6) < 0.05 && std::fabs(r + 9.01) < 0.05);
        A::levels({}, &p, &r); CHECK(p == A::kFloorDb && r == A::kFloorDb);
    }
    {   // hot points: strongest first, named apart, no ripple
        A a; a.update(tones(A::kFft, {{500, -20}, {1200, -30}, {2300, -26}, {530, -24}}), 0, 0);
        auto k = A::peaks(a.db(), 48000, 4000, 8, 200, 6);
        for (auto &t : k) std::printf("      peak %.0f Hz %.1f dB\n", t.hz, t.db);
        CHECK(k.size() == 3 && std::fabs(k[0].hz - 500) < 6 && std::fabs(k[1].hz - 2300) < 3 && std::fabs(k[2].hz - 1200) < 3);
        CHECK(A::peaks(a.db(), 48000, 4000, 1, 200, 6).size() == 1 && A::peaks(a.db(), 48000, 1000, 8, 200, 6).size() == 1);
        // the held line keeps them after the audio has gone
        for (int i = 0; i < 200; ++i) a.update(std::vector<float>(A::kFft, 0.0f), 0.65, 0);
        CHECK(A::peaks(a.peakDb(), 48000, 4000, 8, 200, 6).size() == 3 && a.strongest(48000).hz == 0.0);
        a.clearPeak(); CHECK(A::peaks(a.peakDb(), 48000, 4000, 8, 200, 6).empty());
        A b; b.update(tones(A::kFft, {{500, -20}}), 0, 0); for (int i = 0; i < 25; ++i) b.update(std::vector<float>(A::kFft, 0.0f), 0, 0.48);
        float top = -140; for (float d : b.peakDb()) top = std::max(top, d); CHECK(std::fabs(top + 32) < 1.0);   // 12 dB in a second
    }
    {   // how far the audio reaches: noise through a 200..3000 Hz filter
        std::mt19937 g(1); std::normal_distribution<double> nd(0, 0.05); std::uniform_real_distribution<double> ph(0, 2 * kPi);
        std::vector<std::pair<double, double>> f; for (double h = 200; h <= 3000; h += 7) f.push_back({h, ph(g)});
        A a; std::vector<float> x(A::kFft);
        for (int b = 0; b < 100; ++b) { for (int i = 0; i < A::kFft; ++i) { double s = 0; if (b < 12) for (auto &p : f) s += std::sin(2 * kPi * p.first * (i + b * 1920) / 48000 + p.second); x[i] = float(s * 0.002); } if (b < 12) a.update(x, 0.65, 0); }
        double lo = 0, hi = 0; CHECK(a.reach(48000, 40, &lo, &hi)); std::printf("      200..3000 read as %.0f..%.0f\n", lo, hi);
        CHECK(std::fabs(lo - 200) < 50 && std::fabs(hi - 3000) < 50);
    }
    {   // the waveform holds still whatever the block starts on
        bool still = true;
        for (int s = 0; s < 40; ++s) { auto v = tones(6000 + s * 13, {{440, -10}}); std::vector<float> x(v.begin() + s * 13, v.end());
            const int at = A::trigger(x, 960); still &= at + 960 <= int(x.size()) && x[at] >= 0 && x[at] < 0.03f && x[at + 5] > x[at]; }
        CHECK(still); CHECK(A::trigger(std::vector<float>(3000, 0.0f), 960) == 2040 && A::trigger(std::vector<float>(100), 960) == 0);
    }
    {   // feed: off = nothing; two threads; gain
        AudioScopeFeed f; double lr[4] = {1, 2, 3, 4}; f.feedRx(lr, 2, 0.5); CHECK(f.written(AudioScopeFeed::Rx1) == 0);
        f.setOn(true); f.feedRx(lr, 2, 0.5); std::vector<float> v; f.latest(AudioScopeFeed::Rx1, 3, v); CHECK(v == (std::vector<float>{0, 0.5f, 1.5f}));
        f.latest(AudioScopeFeed::Rx2, 2, v); CHECK(v == (std::vector<float>{1, 2})); CHECK(f.written(AudioScopeFeed::Tx) == 0);
        std::atomic<bool> go{true}; std::thread t([&] { double m[64]; std::uint64_t c = 0; while (go) { for (double &d : m) d = double(c++ % 100000); f.feedTx(m, 64); std::this_thread::sleep_for(std::chrono::microseconds(50)); } });
        bool good = true; QElapsedTimer e; e.start(); while (e.elapsed() < 1000) { if (f.written(AudioScopeFeed::Tx) < 8000) continue; f.latest(AudioScopeFeed::Tx, 8000, v); for (size_t i = 1; i < v.size(); ++i) good &= v[i] == v[i - 1] + 1 || (v[i] == 0 && v[i - 1] == 99999); }
        go = false; t.join(); CHECK(good);
    }
    CHECK(AudioScopePanel::spanFor(3000) == 4000 && AudioScopePanel::spanFor(850) == 1000 && AudioScopePanel::spanFor(10000) == 12000 && AudioScopePanel::spanFor(2400) == 3000);
    {   // the panel
        AudioScopeFeed f; AudioScopePanel p(&f); p.resize(560, 380); AudioScopePanel::State st; st.txHiHz = 4000;
        p.setStateSource([&] { return st; }); int runs = 0; QObject::connect(&p, &AudioScopePanel::runningChanged, [&](bool on) { runs += on ? 1 : -1; });
        CHECK(!f.on()); p.show(); app.processEvents(); CHECK(f.on() && runs == 1);
        std::mt19937 g(2); std::normal_distribution<double> nd(0, 1); double t = 0;
        auto run = [&](bool tx, double scale) { for (int k = 0; k < 40; ++k) { double lr[3840], m[1920];
            for (int i = 0; i < 1920; ++i, t += 1.0 / 48000) { const double e = 0.6 + 0.4 * std::sin(2 * kPi * 3 * t);
                const double s = scale * e * (0.3 * std::sin(2 * kPi * 480 * t) + 0.18 * std::sin(2 * kPi * 960 * t) + 0.1 * std::sin(2 * kPi * 1440 * t) + 0.12 * std::sin(2 * kPi * 2400 * t)) + 0.0004 * nd(g);
                lr[2 * i] = lr[2 * i + 1] = m[i] = s; }
            if (tx) f.feedTx(m, 1920); else f.feedRx(lr, 1920, 1.0); p.tick(); } };
        auto pic = [&](const char *n) { app.processEvents(); if (argc > 1) p.grab().save(QString(argv[1]) + n); else p.grab(); };
        run(false, 0.6); pic("_rx.png");
        {   // nothing smeared by the start: the peak line is silent between tones
            double worst = -140; const auto &pk = p.analysis().peakDb();
            for (int i = 0; i < int(pk.size()); ++i) { const double h = i * 48000.0 / 4096; bool clear = true; for (double q : {480., 960., 1440., 2400.}) clear &= std::fabs(h - q) > 90; if (clear) worst = std::max(worst, double(pk[i])); }
            double lo = 0, hi = 0; CHECK(p.analysis().reach(48000, 40, &lo, &hi)); std::printf("      between tones %.0f dB, audio %.0f..%.0f\n", worst, lo, hi);
            CHECK(worst < -70 && std::fabs(lo - 480) < 60 && std::fabs(hi - 2400) < 60);
        }
        QToolButton *hold = nullptr, *cmp = nullptr; for (auto *b : p.findChildren<QToolButton *>()) { if (b->text() == "Hold") hold = b; if (b->text() == "Compare") cmp = b; CHECK(b->focusPolicy() == Qt::NoFocus || b->text().isEmpty()); }
        CHECK(hold && cmp); cmp->click(); CHECK(p.comparing());
        st.tx = true; run(true, 1.6); pic("_tx.png");
        auto press = [&](QPoint at) { QMouseEvent e(QEvent::MouseButtonPress, at, p.mapToGlobal(at), Qt::LeftButton, Qt::LeftButton, Qt::NoModifier); app.sendEvent(&p, &e); };
        press({200, 250}); CHECK(p.held() && hold->isChecked()); press({200, 250}); CHECK(!p.held());
        auto wheel = [&](QPoint at, int d) { QWheelEvent e(at, p.mapToGlobal(at), {}, {0, d}, Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false); app.sendEvent(&p, &e); };
        CHECK(p.rangeDb() == 70); wheel({200, 280}, 120); CHECK(p.rangeDb() == 65); wheel({200, 60}, 120); CHECK(p.rangeDb() == 65);
        for (int i = 0; i < 40; ++i) wheel({200, 280}, -120); CHECK(p.rangeDb() == 110); for (int i = 0; i < 40; ++i) wheel({200, 280}, 120); CHECK(p.rangeDb() == 30);
        cmp->click(); CHECK(!p.comparing());
        int n = 0; for (auto *m : p.optionsMenu()->findChildren<QMenu *>()) for (auto *a : m->actions()) { a->trigger(); run(st.tx, 1.0); p.grab(); ++n; }
        std::printf("      %d options tried\n", n); CHECK(n >= 24);
        st.tx = false; st.rx2 = true; st.rxMode = "CWU"; st.rxLoHz = 350; st.rxHiHz = 850; run(false, 0.2); pic("_last.png");
        for (QSize s : {QSize(240, 160), QSize(1600, 200), QSize(250, 900), QSize(10, 10)}) { p.resize(s); app.processEvents(); p.grab(); }
        QElapsedTimer c; c.start(); p.resize(900, 500); for (int i = 0; i < 50; ++i) { run(false, 0.0); i += 9; p.grab(); } std::printf("      %.2f ms per picture\n", c.elapsed() / 205.0);
        p.hide(); app.processEvents(); CHECK(!f.on() && runs == 0);
    }
    std::printf(g_fail ? "test_audio_scope: %d FAILURE(S)\n" : "test_audio_scope: ALL PASS\n", g_fail);
    return g_fail ? 1 : 0;
}
