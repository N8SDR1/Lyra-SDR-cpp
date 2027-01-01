// AGC remembered per band and mode (agcmemory.h), with a pretend radio.
#include "agcmemory.h"

#include <QCoreApplication>
#include <QDir>
#include <QSettings>
#include <QTemporaryDir>
#include <cstdio>

using lyra::ui::AgcMemory;
using lyra::ui::AgcMemoryLinks;

static int g_fail = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL line %d  %s\n", __LINE__, #c); ++g_fail; } } while (0)

// Behaves like the engine: a hand-set threshold ends Auto, and every
// change reports back.
struct Radio {
    QString band = "40m", mode = "SSB", speed = "med";
    double thr = -100; bool autoOn = false, paused = false;
    AgcMemory *m = nullptr;
    void poke() { if (m) m->onAgcChanged(); }
    void setSpeed(const QString &s) { if (s != speed) { speed = s; poke(); } }
    void setAuto(bool on) { if (on != autoOn) { autoOn = on; poke(); } }
    void setThr(double d) { setAuto(false); if (d != thr) { thr = d; poke(); } }
    void drift(double d) { thr = d; if (!autoOn) poke(); }   // as wired in MainWindow
    void go(const QString &b, const QString &md) { band = b; mode = md; m->onPlaceChanged(); }
    AgcMemoryLinks links() {
        AgcMemoryLinks l;
        l.key = [this] { return paused ? QString() : "agc_mem/" + band + "/" + mode; };
        l.speed = [this] { return speed; };
        l.setSpeed = [this](const QString &s) { setSpeed(s); };
        l.thresholdDb = [this] { return thr; };
        l.setThresholdDb = [this](double d) { setThr(d); };
        l.autoOn = [this] { return autoOn; };
        l.setAutoOn = [this](bool on) { setAuto(on); };
        return l;
    }
};
static void settle() { for (int i = 0; i < 5; ++i) QCoreApplication::processEvents(); }
static bool has(const char *k) { return QSettings().contains(QString("agc_mem/%1/speed").arg(k)); }

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    QTemporaryDir dir;
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, dir.path());
    app.setOrganizationName("t"); app.setApplicationName("t");

    {   // off by default: one AGC everywhere, nothing stored
        Radio r; AgcMemory m(r.links()); r.m = &m;
        CHECK(!m.enabled());
        r.setSpeed("fast"); r.go("20m", "CW"); settle();
        CHECK(r.speed == "fast"); CHECK(!has("40m/SSB")); CHECK(!has("20m/CW"));
    }
    {
        Radio r; AgcMemory m(r.links()); r.m = &m;
        m.setEnabled(true); settle();
        CHECK(has("40m/SSB")); CHECK(r.speed == "med");

        // a new pair keeps the AGC in use, then goes its own way
        r.go("40m", "CW"); settle();
        CHECK(r.speed == "med");
        r.setSpeed("fast"); r.setThr(-90);
        r.go("40m", "SSB"); CHECK(r.speed == "med");  CHECK(r.thr == -100);
        r.go("40m", "CW");  CHECK(r.speed == "fast"); CHECK(r.thr == -90);

        // Auto comes back as Auto; its drifting threshold is never stored
        r.go("20m", "SSB"); settle(); r.setThr(-80); r.setAuto(true); r.drift(-120); r.drift(-121);
        CHECK(QSettings().value("agc_mem/20m/SSB/threshold").toDouble() == -80);
        r.go("40m", "SSB"); CHECK(!r.autoOn); CHECK(r.thr == -100);
        r.go("20m", "SSB"); CHECK(r.autoOn);

        // passing through "new band, old mode" stores nothing for it
        r.go("15m", "SSB"); r.go("15m", "CW"); settle();
        CHECK(!has("15m/SSB")); CHECK(has("15m/CW"));

        // mode and AGC changed in one go (a macro): the AGC sticks
        r.go("10m", "CW"); r.setSpeed("slow"); settle();
        r.go("40m", "SSB"); r.go("10m", "CW"); CHECK(r.speed == "slow");

        // an AGC change seen before the band change belongs to the new band
        r.band = "12m"; r.setSpeed("off"); m.onPlaceChanged(); settle();
        r.go("10m", "CW"); CHECK(r.speed == "slow");
        r.go("12m", "CW"); CHECK(r.speed == "off");

        // paused (Remote): nothing recalled, nothing stored; then picks up
        r.go("40m", "SSB"); r.paused = true; m.onPlaceChanged();
        r.setSpeed("slow"); r.go("40m", "CW"); CHECK(r.speed == "slow");
        r.paused = false; m.onPlaceChanged(); CHECK(r.speed == "fast");
        r.go("40m", "SSB"); CHECK(r.speed == "med");
    }
    {   // after a restart
        Radio r; r.mode = "CW"; AgcMemory m(r.links()); r.m = &m;
        CHECK(m.enabled()); CHECK(r.speed == "fast"); CHECK(r.thr == -90);
        m.setEnabled(false); r.go("40m", "SSB"); CHECK(r.speed == "fast");
        m.setEnabled(true); CHECK(r.speed == "med");
        CHECK(AgcMemory::instance() == &m);
    }
    CHECK(AgcMemory::instance() == nullptr);
    std::printf(g_fail ? "%d FAILED\n" : "ALL PASS\n", g_fail);
    return g_fail ? 1 : 0;
}
