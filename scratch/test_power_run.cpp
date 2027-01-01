// Power curve: every way the measuring can end, against a pretend radio.
#include <QApplication>
#include <QComboBox>
#include <QElapsedTimer>
#include <QLabel>
#include <QPushButton>
#include <cmath>
#include <cstdio>
#include <random>
#include "bands.h"
#include "powercurvebox.h"
using namespace lyra::tx; using lyra::ui::PowerCurveBox;
static int g_fail = 0;
#define CHECK(x) do { const bool ok = (x); std::printf("%s %s\n", ok ? "ok   " : "FAIL ", #x); if (!ok) ++g_fail; } while (0)
static void spin(int ms) { QElapsedTimer t; t.start(); while (t.elapsed() < ms) QCoreApplication::processEvents(QEventLoop::AllEvents, 5); }
struct Sim {
    bool armed = false, key = false, air = false, refuseKey = false, neverAir = false, coarse = false, dead = false, airWhenArmedOff = false;
    int over = -1, slider = 20, keys = 0, unkeys = 0, highest = 0; double gain = 100, rho2 = 0.002; QString no, prot;
    std::function<void()> pulse; QElapsedTimer moved; double prev = 0; std::mt19937 g{5}; std::normal_distribution<double> nd{0, 1};
    double part(int raw) const { return std::min(1.0, raw / 255.0 * gain / 100 / (coarse ? 0.9375 : 1)); }
    double truth(int raw) const { const double x = part(raw); if (coarse) { const double d = (std::lround(255 * x) >> 4) / 15.0; return 5.2 * std::pow(d * x, 1.1); } return 17.7 * std::tanh(4.2 * x * std::sqrt(x + 0.05)); }
    double now() { const double t = truth(over < 0 ? slider : over); return t + (prev - t) * std::exp(-double(moved.elapsed()) / 30.0); }
    double fwd() { return dead ? 0 : air && armed ? std::max(0.0, now() * (1 + 0.003 * nd(g))) : 0.0; }
    PowerRun::Radio radio() { PowerRun::Radio r;
        r.refuse = [this] { return no; };
        r.carrier = [this](bool on) { if (!on && air && key == false) airWhenArmedOff = true; armed = on; over = on ? 60 : -1; };
        r.drive = [this](int raw) { if (over == raw) return false; if (moved.isValid()) prev = now(); over = raw; highest = std::max(highest, raw); moved.start(); return true; };
        r.part = [this](int raw) { return part(raw); }; r.coarse = [this] { return coarse; };
        r.key = [this](bool on) { if (on) { ++keys; if (pulse) pulse(); if (refuseKey) return; key = true; if (!neverAir) QTimer::singleShot(60, [this] { air = key; }); } else { ++unkeys; key = false; QTimer::singleShot(50, [this] { air = key; }); } };
        r.wanted = [this] { return key; }; r.onAir = [this] { return air; }; r.fwdW = [this] { return fwd(); }; r.revW = [this] { return fwd() * rho2; }; r.protection = [this] { return prot; };
        return r; }
};
struct Run { PowerRun s; Sim r; QString note; bool ok = false, over = false;
    Run() { r.pulse = [this] { s.keyedByOther(); }; QObject::connect(&s, &PowerRun::finished, [this](const QString &n, bool k) { note = n; ok = k; over = true; }); }
    QString go() { s.setRadio(r.radio()); return s.start(); }
    void wait(int ms = 40000) { QElapsedTimer t; t.start(); while (!over && t.elapsed() < ms) spin(10); spin(80); }
    bool clean() const { return !s.running() && !r.armed && !r.air && !r.key && r.over == -1 && r.slider == 20 && !r.airWhenArmedOff; } };
int main(int argc, char **argv) {
    if (qEnvironmentVariableIsSet("QT_QPA_PLATFORM_PLUGIN_PATH")) qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    { std::vector<PowerPoint> c{{10, 0.1, 1}, {50, 0.5, 9}, {255, 1, 10}}; CHECK(wattsAt(c, 0) == 0 && std::fabs(wattsAt(c, 0.05) - 0.5) < 1e-9 && std::fabs(wattsAt(c, 0.3) - 5) < 1e-9 && wattsAt(c, 1) == 10 && wattsAt(c, 2) == 10 && wattsAt({}, 0.5) == 0 && wattsAt(c, NAN) == 0); }
    for (bool coarse : {false, true}) for (double gain : {60.0, 100.0, 150.0}) { Sim s; s.coarse = coarse; s.gain = gain; auto v = PowerRun::steps([&](int r) { return s.part(r); }, coarse); bool up = true; for (size_t i = 1; i < v.size(); ++i) up &= s.part(v[i]) > s.part(v[i - 1]); std::printf("      %s gain %.0f: %d steps, %d to %d\n", coarse ? "16-step" : "smooth", gain, int(v.size()), v.front(), v.back()); CHECK(up && v.front() > 0 && (gain < 100 ? v.back() == 255 : s.part(v.back()) == 1.0) && v.size() >= 12 && v.size() <= 34); }
    for (bool coarse : {false, true}) {                      // a whole good run
        Run t; t.r.coarse = coarse; QElapsedTimer c; c.start(); CHECK(t.go().isEmpty() && t.r.over == PowerRun::steps([&](int r) { return t.r.part(r); }, coarse)[0]); t.wait(); double worst = 0, mid = 0; for (int r = 0; r < 256; ++r) mid = std::max(mid, std::fabs(wattsAt(t.s.points(), t.r.part(r)) - t.r.truth(r))); for (auto &p : t.s.points()) worst = std::max(worst, std::fabs(p.watts - t.r.truth(p.raw)));
        std::printf("      %s: %s %.1f s, %d points, worst %.2f W at a point, %.2f W between\n", coarse ? "16-step" : "smooth", qPrintable(t.note), c.elapsed() / 1000.0, int(t.s.points().size()), worst, mid); CHECK(t.ok && t.clean() && t.r.keys == 1 && worst < 0.15 && mid < 0.3); }
    { Run t; t.r.no = "Inhibited"; CHECK(t.go() == "Inhibited" && t.r.keys == 0 && !t.r.armed); }
    { Run t; t.r.refuseKey = true; CHECK(!t.go().isEmpty() && t.clean()); }
    { Run t; t.r.neverAir = true; t.go(); t.wait(); CHECK(!t.ok && t.clean() && t.note.contains("did not go on")); }
    { Run t; t.go(); spin(900); t.s.stop("Stopped."); t.wait(); CHECK(!t.ok && t.clean() && t.note == "Stopped."); }
    { Run t; t.go(); spin(900); t.r.key = false; t.r.air = false; t.wait(); CHECK(!t.ok && t.clean() && t.note.contains("transmission ended")); }
    { Run t; t.go(); spin(900); t.s.keyedByOther(); CHECK(!t.s.running() && !t.r.armed && t.r.over == -1 && t.r.key && t.r.unkeys == 0 && t.over && !t.ok); }
    { Run t; t.go(); spin(900); t.r.prot = "SWR 5.2:1"; t.wait(); CHECK(!t.ok && t.clean() && t.note.contains("5.2")); }
    { Run t; t.r.prot = "SWR 4:1"; t.r.pulse = [&] { QTimer::singleShot(40, [&] { t.r.prot.clear(); }); t.s.keyedByOther(); }; t.go(); spin(900); CHECK(t.s.running()); t.s.stop("x"); t.wait(); CHECK(t.clean()); }   // a trip from before
    { Run t; t.r.rho2 = 0.25; t.go(); t.wait(); std::printf("      %s (highest drive %d)\n", qPrintable(t.note), t.r.highest); CHECK(!t.ok && t.clean() && t.note.contains("dummy load") && t.r.highest < 40); }   // antenna or nothing connected
    { Run t; t.r.dead = true; t.go(); t.wait(); std::printf("      %s (highest drive %d)\n", qPrintable(t.note), t.r.highest); CHECK(!t.ok && t.clean() && t.note.contains("no power") && t.r.highest < 255); }
    { Run t; t.go(); spin(1500); t.r.over = 200; t.r.moved.start(); t.wait(); double worst = 0; for (auto &p : t.s.points()) worst = std::max(worst, std::fabs(p.watts - t.r.truth(p.raw))); CHECK(t.ok && t.clean() && worst < 0.15); }   // Tune slider moved meanwhile
    { Run t; t.go(); CHECK(!t.s.start().isEmpty()); t.s.stop("x"); t.wait(); CHECK(t.clean()); }
    {   // the box in Settings
        Sim r; PowerCurveBox b; PowerCurveBox::Host h; std::map<int, PowerCurveBox::Curve> kept; int dial = 1, asks = 0; double trim = 1; bool yes = false; QString asked;
        h.radio = r.radio(); h.dialBand = [&] { return dial; }; h.curve = [&](int i) { return kept[i]; }; h.save = [&](int i, const PowerCurveBox::Curve &c) { kept[i] = c; }; h.part = [&](int raw, int) { return r.part(raw); }; h.trim = [&](int) { return trim; }; h.driveRaw = [] { return 36; }; h.tuneRaw = [] { return 20; }; h.confirm = [&](const QString &t) { ++asks; asked = t; return yes; };
        r.pulse = [&] { b.onKeyIntent(); }; b.setHost(h); b.resize(640, 330); b.show(); spin(50);
        auto *go = b.findChildren<QPushButton *>().at(0); auto *clear = b.findChildren<QPushButton *>().at(1); auto *band = b.findChild<QComboBox *>(); auto text = [&] { QString t; for (auto *l : b.findChildren<QLabel *>()) if (l->isVisible()) t += l->text() + "|"; return t; };
        auto done = [&] { QElapsedTimer t; t.start(); while (b.run()->running() && t.elapsed() < 40000) spin(20); spin(80); };
        auto pic = [&](const char *n) { app.processEvents(); if (argc > 1) b.grab().save(QString(argv[1]) + n); else b.grab(); };
        const QString nm = QString::fromUtf8(lyra::paPowerBandName(1)); CHECK(go->text().contains(nm) && band->currentData().toInt() == 1 && !clear->isEnabled()); pic("_empty.png");
        go->click(); CHECK(asks == 1 && r.keys == 0 && asked.contains("FULL") && asked.contains("amplifier")); yes = true;
        go->click(); CHECK(b.run()->running() && go->text() == "Stop"); spin(2500); pic("_run.png"); done(); std::printf("      %s\n", qPrintable(text())); CHECK(kept[1].points.size() > 10 && text().contains("is measured: 17.") && text().contains("Drive 14 %") && clear->isEnabled()); pic("_done.png");
        const auto was = kept[1].points.size(); trim = 2; spin(600); std::printf("      %s\n", qPrintable(text())); r.gain = 80; spin(600); b.grab(); r.gain = 100; trim = 1;
        go->click(); spin(900); go->click(); done(); CHECK(kept[1].points.size() == was && text().contains("Nothing was saved") && !r.key && !r.armed);   // a stopped run keeps the old curve
        go->click(); spin(900); b.onDialMoved(); done(); CHECK(text().contains("you tuned") && !r.key); go->click(); spin(900); b.hide(); done(); CHECK(!r.key && !r.armed && kept[1].points.size() == was); b.show();
        band->setCurrentIndex(3); spin(600); CHECK(band->currentIndex() == 3 && !clear->isEnabled()); dial = 4; spin(600); CHECK(band->currentData().toInt() == 4); dial = -1; spin(600); const int k = r.keys; go->click(); CHECK(r.keys == k && text().contains("Tune to a band")); dial = 1; spin(600); clear->click(); CHECK(kept[1].points.empty());
        for (QSize s : {QSize(120, 200), QSize(1500, 260)}) { b.resize(s); spin(5); b.grab(); }
    }
    std::printf(g_fail ? "test_power_run: %d FAILURE(S)\n" : "test_power_run: ALL PASS\n", g_fail); return g_fail ? 1 : 0;
}
