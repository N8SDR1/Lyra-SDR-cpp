// SWR sweep: every way it can end, against a pretend radio and antenna.
#include <QApplication>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QElapsedTimer>
#include <QLabel>
#include <QMouseEvent>
#include <QPushButton>
#include <QSettings>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QToolButton>
#include <cmath>
#include <cstdio>
#include <random>
#include "bands.h"
#include "swrsweeppanel.h"
using lyra::tx::SwrSweep; using lyra::ui::SwrSweepPanel;
static int g_fail = 0;
#define CHECK(x) do { const bool ok = (x); std::printf("%s %s\n", ok ? "ok   " : "FAIL ", #x); if (!ok) ++g_fail; } while (0)
struct Sim {
    bool tone = false, key = false, air = false, refuseKey = false, neverAir = false; int pct = 0; quint32 tx = 0, dial = 3630000; QString no, prot;
    double res = 3.62e6, q = 14, minSwr = 1.15, full = 100; QElapsedTimer moved, keyed; double prev = 1; int keys = 0, unkeys = 0; double worst = 0; quint32 lo = ~0u, hi = 0; bool toneAtDial = false;
    std::mt19937 g{3}; std::normal_distribution<double> nd{0, 1};
    double truth(double hz) const { const double x = q * (hz / res - res / hz); const double r = minSwr; const double rr = (r - 1) * (r - 1) + x * x, s = (r + 1) * (r + 1) + x * x; const double rho = std::sqrt(rr / s); return (1 + rho) / (1 - rho); }
    double swrNow() { const double t = truth(tx), k = std::exp(-double(moved.elapsed()) / 40.0); return t + (prev - t) * k; }   // telemetry lags
    double fwd() { return air && tone ? full * pct * pct / 1e4 * (1 + 0.004 * nd(g)) : 0.0; }
    double rev() { if (!air || !tone) return 0; const double s = swrNow(), rho = (s - 1) / (s + 1); return full * pct * pct / 1e4 * rho * rho * (1 + 0.004 * nd(g)); }
    std::function<void()> pulse;
    SwrSweep::Radio radio() { SwrSweep::Radio r;
        r.refuse = [this] { return no; };
        r.carrier = [this](bool on) { tone = on; if (!on) tx = dial; };
        r.power = [this](int p) { pct = p; };
        r.txHz = [this](quint32 h) { if (!tone) return; if (moved.isValid()) prev = swrNow(); tx = h; moved.start(); if (air) { worst = std::max(worst, truth(h)); lo = std::min(lo, h); hi = std::max(hi, h); } };
        r.key = [this](bool on) { if (on) { ++keys; if (pulse) pulse(); if (refuseKey) return; key = true; keyed.start(); if (!neverAir) QTimer::singleShot(60, [this] { air = key; }); } else { ++unkeys; key = false; QTimer::singleShot(50, [this] { if (tone && tx == dial && air) toneAtDial = true; air = key; }); } };
        r.wanted = [this] { return key; }; r.onAir = [this] { return air; }; r.fwdW = [this] { return fwd(); }; r.revW = [this] { return rev(); }; r.protection = [this] { return prot; };
        return r; }
};
static void spin(int ms) { QElapsedTimer t; t.start(); while (t.elapsed() < ms) QCoreApplication::processEvents(QEventLoop::AllEvents, 5); }
struct Run { SwrSweep s; Sim r; QString note; bool ok = false, over = false;
    Run() { s.setRadio(r.radio()); r.pulse = [this] { s.keyedByOther(); }; QObject::connect(&s, &SwrSweep::finished, [this](const QString &n, bool k) { note = n; ok = k; over = true; }); }
    QString go(double lo, double hi, int n, double stop = 4, int pct = 20) { SwrSweep::Plan p; p.hz = SwrSweepPanel::steps(lo, hi, n, [](double h) { return lyra::bandIndexForFreq(int(h)) >= 0; }); p.startHz = r.dial; p.stopSwr = stop; p.powerPct = pct; return s.start(p); }
    void wait(int ms = 30000) { QElapsedTimer t; t.start(); while (!over && t.elapsed() < ms) spin(10); spin(80); }
    bool clean() const { return !s.running() && !r.tone && !r.air && !r.key && r.tx == r.dial; } };
int main(int argc, char **argv) {
    if (qEnvironmentVariableIsSet("QT_QPA_PLATFORM_PLUGIN_PATH")) qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv); QTemporaryDir td; QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, td.path()); app.setOrganizationName("t"); app.setApplicationName("t");
    auto in = [](double h) { return lyra::bandIndexForFreq(int(h)) >= 0; };
    CHECK(SwrSweep::swrFrom(10, 0) == 1.0 && std::fabs(SwrSweep::swrFrom(9, 1) - 2.0) < 1e-9 && SwrSweep::swrFrom(0.1, 0.1) == 0 && SwrSweep::swrFrom(NAN, 1) == 0 && SwrSweep::swrFrom(5, 9) < 100);
    {   // where it may transmit
        auto a = SwrSweepPanel::steps(3.5e6, 3.7e6, 51, in); CHECK(a.size() == 51 && a.front() == 3501000 && a.back() == 3700000);
        a = SwrSweepPanel::steps(3.4e6, 4.3e6, 21, in); CHECK(a.front() >= 3501000 && a.back() <= 3999000);
        CHECK(SwrSweepPanel::steps(5.33e6, 5.4e6, 21, in).empty()); CHECK(SwrSweepPanel::steps(6e6, 6.5e6, 21, in).empty()); CHECK(SwrSweepPanel::steps(3.7e6, 3.6e6, 21, in).empty());
        a = SwrSweepPanel::steps(3.9e6, 7.1e6, 101, in); bool good = !a.empty(); for (auto h : a) good &= in(h - 1000.0) && in(h + 1000.0) && !(h > 5000000 && h < 5500000); CHECK(good);
    }
    CHECK(SwrSweepPanel::grade(1.0) == 0 && SwrSweepPanel::grade(1.5) == 0 && SwrSweepPanel::grade(1.51) == 1 && SwrSweepPanel::grade(2.49) == 1 && SwrSweepPanel::grade(2.5) == 2);
    {   // a whole good sweep
        Run t; t.r.q = 11; QElapsedTimer c; c.start(); CHECK(t.go(3.5e6, 3.7e6, 21).isEmpty()); t.wait(); std::printf("      %s  %.1f s\n", qPrintable(t.note), c.elapsed() / 1000.0);
        CHECK(t.ok && t.clean() && t.r.keys == 1 && !t.r.toneAtDial); double worst = 0; int n = 0; for (auto &p : t.s.points()) if (p.swr > 0) { ++n; worst = std::max(worst, std::fabs(p.swr - t.r.truth(p.hz)) / t.r.truth(p.hz)); }
        std::printf("      %d points, worst error %.1f %%\n", n, worst * 100); CHECK(n == 21 && worst < 0.05); const int b = SwrSweep::best(t.s.points()); CHECK(std::fabs(t.s.points()[b].hz - 3.62e6) < 11000);
        double lo, hi; bool ol, oh; CHECK(SwrSweep::width(t.s.points(), 1.5, &lo, &hi, &ol, &oh)); double tl = 3.62e6, th = 3.62e6; while (t.r.truth(tl) < 1.5) tl -= 100; while (t.r.truth(th) < 1.5) th += 100;
        std::printf("      under 1.5: %.0f..%.0f, really %.0f..%.0f\n", lo, hi, tl, th); CHECK(std::fabs(lo - tl) < 6000 && std::fabs(hi - th) < 6000 && !ol && !oh); }
    {   // a sharp antenna: turns back at the limit on both sides
        Run t; t.r.q = 40; t.go(3.5e6, 3.8e6, 31, 4); t.wait(); std::printf("      %s worst sent into %.1f:1\n", qPrintable(t.note), t.r.worst); CHECK(t.ok && t.clean() && t.note.contains("both sides")); CHECK(t.r.lo > 3501000 && t.r.hi < 3799000);
        int over = 0; for (auto &p : t.s.points()) over += p.swr >= 4; CHECK(over == 2); }
    { Run t; t.r.res = 3.9e6; t.r.q = 60; t.go(3.5e6, 3.7e6, 21); t.wait(); CHECK(!t.ok && t.clean() && t.note.contains("at the start") && t.r.lo == t.r.hi); }
    { Run t; t.r.no = "Inhibited"; CHECK(t.go(3.5e6, 3.7e6, 21) == "Inhibited" && t.r.keys == 0 && !t.r.tone); }
    { Run t; t.r.refuseKey = true; CHECK(!t.go(3.5e6, 3.7e6, 21).isEmpty() && t.clean()); }
    { Run t; t.r.neverAir = true; t.go(3.5e6, 3.7e6, 21); t.wait(); CHECK(!t.ok && t.clean() && t.note.contains("did not go on")); }
    { Run t; t.go(3.5e6, 3.7e6, 21); spin(900); t.s.stop("Stopped."); t.wait(); CHECK(!t.ok && t.clean() && t.note == "Stopped."); }
    { Run t; t.go(3.5e6, 3.7e6, 21); spin(900); t.r.key = false; t.r.air = false; t.wait(); CHECK(!t.ok && t.clean() && t.note.contains("transmission ended")); }     // MOX off, timeout, inhibit
    { Run t; t.go(3.5e6, 3.7e6, 21); spin(900); t.s.keyedByOther(); CHECK(!t.s.running() && !t.r.tone && t.r.tx == t.r.dial && t.r.key && t.r.unkeys == 0 && t.over); }     // foot switch: mic takes over
    { Run t; t.go(3.5e6, 3.7e6, 21); spin(900); t.r.prot = "SWR 5.2:1"; t.wait(); CHECK(!t.ok && t.clean() && t.note.contains("5.2")); }
    { Run t; t.go(3.5e6, 3.7e6, 21, 4, 2); t.wait(); std::printf("      %s\n", qPrintable(t.note)); CHECK(!t.ok && t.clean() && t.note.contains("too little power")); }
    { Run t; t.go(3.5e6, 3.7e6, 21); CHECK(!t.go(3.5e6, 3.7e6, 21).isEmpty()); t.s.stop("x"); t.wait(); CHECK(t.clean()); }
    {   // the window
        Sim r; r.q = 13; SwrSweepPanel p; SwrSweepPanel::Host h; int tunes = 0, asks = 0; bool yes = true; QString asked;
        h.radio = r.radio(); h.inHamBand = in; h.dialHz = [&] { return r.dial; }; h.tune = [&](quint32 f) { ++tunes; r.dial = f; if (!r.tone) r.tx = f; p.onDialMoved(); }; h.antenna = [] { return QString("Dipole"); }; h.maxPowerPct = [] { return 30; }; h.protectLimit = [] { return 5.0; }; h.confirm = [&](const QString &t) { ++asks; asked = t; return yes; };
        r.pulse = [&] { p.onKeyIntent(); }; p.setHost(h); p.resize(620, 430); p.show(); spin(50);
        auto boxes = p.findChildren<QDoubleSpinBox *>(); auto *band = p.findChildren<QComboBox *>().at(0); auto *steps = p.findChildren<QComboBox *>().at(1); auto *go = p.findChild<QPushButton *>(); auto *pw = p.findChild<QSpinBox *>(); auto *note = p.findChild<QLabel *>(QString(), Qt::FindDirectChildrenOnly);
        auto btn = [&](const char *t) { for (auto *b : p.findChildren<QToolButton *>()) if (b->text() == t) return b; return static_cast<QToolButton *>(nullptr); };
        CHECK(band->currentText() == "80m" && band->findText("60m") < 0); CHECK(std::fabs(boxes[0]->value() - 3.5) < 0.0015 && std::fabs(boxes[1]->value() - 4.0) < 0.0015);
        auto done = [&] { QElapsedTimer t; t.start(); while (p.busy() && t.elapsed() < 30000) spin(20); spin(60); };
        steps->setCurrentIndex(0); pw->setValue(60); boxes[0]->setValue(3.5); boxes[1]->setValue(3.7);
        yes = false; go->click(); CHECK(!p.busy() && r.keys == 0 && asks == 1); yes = true; go->click(); std::printf("      %s\n", qPrintable(asked.section('\n', 0, 0)));
        CHECK(p.busy() && r.pct == 30 && !pw->isEnabled() && go->text() == "Stop"); done(); std::printf("      %s\n", qPrintable(note->text())); CHECK(r.keys == 1 && tunes == 0 && r.dial == 3630000 && r.lo >= 3501000 && r.hi <= 3700000 && note->text().contains("Best"));
        auto pic = [&](const char *n) { app.processEvents(); if (argc > 1) p.grab().save(QString(argv[1]) + n); else p.grab(); }; pic("_swr.png");
        btn("Save")->click(); CHECK(p.saved().size() == 1 && p.saved()[0].powerPct == 30 && p.saved()[0].antenna == "Dipole");
        auto *cmp = p.findChildren<QComboBox *>().at(3); cmp->setCurrentIndex(1); r.res = 3.57e6; go->click(); done(); pic("_cmp.png");
        { SwrSweepPanel q; CHECK(q.saved().size() == 1 && q.saved()[0].points.size() == p.saved()[0].points.size()); }
        // SWR protection lower than Stop at: says so, and only then
        r.res = 3.95e6; r.q = 60; p.findChildren<QComboBox *>().at(2)->setCurrentText("8:1"); go->click(); done(); std::printf("      %s\n", qPrintable(note->text())); CHECK(note->text().contains("Stopped at the start") && note->text().contains("protection is set to 5.0") && !note->text().contains("Raise Stop at"));
        p.findChildren<QComboBox *>().at(2)->setCurrentText("3:1"); go->click(); done(); std::printf("      %s\n", qPrintable(note->text())); CHECK(note->text().contains("Raise Stop at") && !note->text().contains("protection")); p.findChildren<QComboBox *>().at(2)->setCurrentText("8:1");
        r.keys = 2; tunes = 0; r.res = 3.62e6; r.q = 5; go->click(); done(); CHECK(!note->text().contains("protection")); r.keys = 2;
        // another band: moves there, sweeps, comes back
        r.res = 14.2e6; r.q = 5; band->setCurrentText("20m"); go->click(); CHECK(p.busy() && r.keys == 2 && r.dial > 14e6 && !r.key); done(); CHECK(r.keys == 3 && r.dial == 3630000 && tunes == 2 && r.tx == r.dial); std::printf("      %s\n", qPrintable(note->text()));
        go->click(); spin(200); go->click(); CHECK(!p.busy() && r.keys == 3 && r.dial == 3630000);                    // stopped before it keyed
        go->click(); spin(1500); r.dial = 14250000; p.onDialMoved(); done(); CHECK(r.dial == 14250000 && !r.key && note->text().contains("you tuned"));
        go->click(); spin(800); p.hide(); done(); CHECK(!p.busy() && !r.key && !r.tone); p.show(); spin(30);
        band->setCurrentText("80m"); CHECK(std::fabs(boxes[1]->value() - 3.7) < 1e-9);                                  // each band keeps its range
        boxes[0]->setValue(7.0); boxes[1]->setValue(7.2); const int k = r.keys; go->click(); CHECK(!p.busy() && r.keys == k);
        r.dial = 7100000; btn("Around my dial")->click(); CHECK(band->currentText() == "40m" && std::fabs(boxes[0]->value() - 7.05) < 0.0011 && std::fabs(boxes[1]->value() - 7.15) < 0.0011);
        r.dial = 5360000; btn("Around my dial")->click(); CHECK(band->currentText() == "40m");
        btn("Delete")->click(); CHECK(p.saved().empty());
        for (QSize s : {QSize(360, 260), QSize(1500, 300), QSize(200, 900)}) { p.resize(s); spin(5); p.grab(); }
        QSettings().setValue("swrSweep/saved", "[{\"band\":3,\"points\":[[1],[\"x\",2],[3600000,0.2]]},7,\"no\"]"); SwrSweepPanel z; CHECK(z.saved().empty());
    }
    std::printf(g_fail ? "test_swr_sweep: %d FAILURE(S)\n" : "test_swr_sweep: ALL PASS\n", g_fail); return g_fail ? 1 : 0;
}
