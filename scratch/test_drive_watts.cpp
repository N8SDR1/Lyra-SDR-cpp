// Drive and Tune sliders in watts: the numbers, and the real TX panel.
#include <QApplication>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQmlPropertyMap>
#include <QQuickItem>
#include <QQuickWidget>
#include <QWheelEvent>
#include <cmath>
#include <cstdio>
#include "drivewatts.h"
#include "tx/PowerRun.h"
using lyra::ui::DriveWatts; using lyra::tx::PowerPoint;
static int g_fail = 0;
#define CHECK(x) do { const bool ok = (x); std::printf("%s %s\n", ok ? "ok   " : "FAIL ", #x); if (!ok) ++g_fail; } while (0)
// As measured on a real radio: 80 m and 10 m.
static const std::vector<std::pair<int, double>> k80{{2, .1}, {4, .5}, {6, 1.4}, {8, 2.8}, {10, 5.2}, {12, 7.9}, {14, 10.8}, {17, 13.3}, {20, 14.7}, {24, 15.8}, {28, 16.4}, {32, 17}, {36, 17.3}, {40, 17.6}, {50, 17.9}, {60, 18.1}, {70, 18.2}, {85, 18.2}, {100, 18.1}};
static const std::vector<std::pair<int, double>> k10{{2, .01}, {8, .1}, {14, .6}, {20, 1.5}, {28, 3.4}, {32, 4.8}, {36, 6.2}, {40, 7.9}, {50, 11.7}, {60, 14.7}, {70, 16.8}, {85, 18}, {100, 18.4}};
static std::vector<double> table(const std::vector<std::pair<int, double>> &k) { std::vector<PowerPoint> c; for (auto &[p, w] : k) c.push_back({int(std::lround(p * 2.55)), std::lround(p * 2.55) / 255.0, w}); std::vector<double> v; for (int r = 0; r < 256; ++r) v.push_back(lyra::tx::wattsAt(c, r / 255.0)); return v; }
class FakeStream : public QObject { Q_OBJECT Q_PROPERTY(int txDriveLevel MEMBER raw NOTIFY txDriveLevelChanged) Q_PROPERTY(double micGainDb MEMBER mic CONSTANT) Q_PROPERTY(bool moxActive MEMBER mox CONSTANT)
public: int raw = 36, sets = 0; double mic = 0; bool mox = false; Q_INVOKABLE void setTxDriveLevel(int r) { ++sets; if (r == raw) return; raw = r; emit txDriveLevelChanged(r); } signals: void txDriveLevelChanged(int); };
class FakePrefs : public QObject { Q_OBJECT Q_PROPERTY(int tuneDrivePct READ pct WRITE set NOTIFY tuneDrivePctChanged) Q_PROPERTY(int tuneDriveMode MEMBER mode CONSTANT)
public: int p = 8, sets = 0, mode = 1; int pct() const { return p; } void set(int v) { ++sets; if (v == p) return; p = v; emit tuneDrivePctChanged(); } signals: void tuneDrivePctChanged(); };
int main(int argc, char **argv) {
    if (qEnvironmentVariableIsSet("QT_QPA_PLATFORM_PLUGIN_PATH")) qputenv("QT_QPA_PLATFORM", "offscreen");
    qputenv("QT_QUICK_BACKEND", "software"); qputenv("QT_QUICK_CONTROLS_STYLE", "Basic");
    QApplication app(argc, argv);
    bool on = false; double top = 0; std::vector<double> t = table(k80); int asked = 0, changes = 0;
    DriveWatts d({[&] { return on; }, [&] { return top; }, [&] { ++asked; return t; }}); QObject::connect(&d, &DriveWatts::changed, [&] { ++changes; });
    d.refresh(); CHECK(!d.active() && asked == 0 && changes == 0 && d.ofRaw(100) == 0);
    on = true; d.refresh(); CHECK(d.active() && std::fabs(d.top() - 18.2) < 1e-9 && changes == 1); d.refresh(); CHECK(changes == 1);
    CHECK(std::fabs(d.ofPct(10) - 5.2) < 0.06 && std::fabs(d.ofPct(8) - 2.8) < 0.1 && d.pctFor(5) == 10 && d.pctFor(0) == 0 && d.rawFor(-3) == 0 && d.rawFor(NAN) == 0);
    for (auto *k : {&k80, &k10}) for (double want : {0.0, 20.0, 5.0}) { t = table(*k); top = want; d.refresh(); CHECK(d.active() && d.top() <= (want > 0 ? want : 99));
        double worst = 0; bool rise = true, up = true, down = true; for (double w = 0.3; w <= d.top(); w += 0.1) worst = std::max(worst, std::fabs(d.ofRaw(d.rawFor(w)) - w)); for (int r = 1; r < 256; ++r) rise &= d.ofRaw(r) >= d.ofRaw(r - 1);
        int a = 0, n = 0; for (; n < 500 && d.ofRaw(a) < d.ofRaw(255); ++n) { const int b = d.rawStep(a, d.top() / 40); up &= b > a && b <= 255; a = b; } for (; n < 1000 && a > 0; ++n) { const int b = d.rawStep(a, -d.top() / 40); down &= b < a && b >= 0; a = b; } int p = 0; for (; n < 2000 && d.ofPct(p) < d.ofPct(100); ++n) { const int b = d.pctStep(p, 0.1); up &= b > p; p = b; } for (; n < 3000 && p > 0; ++n) { const int b = d.pctStep(p, -0.1); down &= b < p; p = b; }
        std::printf("      top %.1f W: worst %.2f W from what was asked\n", d.top(), worst); CHECK(worst < 0.3 && rise && up && down && a == 0 && p == 0); }
    t = table(k80); top = 0; d.refresh(); CHECK(d.rawStep(255, 1) == 255 && d.ofRaw(d.rawStep(255, -0.5)) < 18.1 && d.rawFor(99) < 255);
    t = {}; d.refresh(); CHECK(!d.active() && d.top() == 0); t = std::vector<double>(256, 0.0); d.refresh(); CHECK(!d.active()); t = std::vector<double>(7, 3.0); d.refresh(); CHECK(!d.active());
    {   // the panel
        on = false; t = table(k80); top = 0; d.refresh(); FakeStream st; FakePrefs pr; QQmlPropertyMap desk, p2, any; desk.insert("deskSide", false); p2.insert("running", true); p2.insert("txOnAirValidated", true); p2.insert("txDriveLimitPercent", 50);
        QQuickWidget w; auto *c = w.rootContext(); for (const char *n : {"Profiles", "Meter", "VoiceKeyer", "Recorder", "Help", "Radio", "WdspEngine", "Wdsp"}) c->setContextProperty(n, &any); c->setContextProperty("Stream", &st); c->setContextProperty("Prefs", &pr); c->setContextProperty("DeskLink", &desk); c->setContextProperty("P2Bridge", &p2); c->setContextProperty("DriveWatts", &d);
        QStringList bad; QObject::connect(w.engine(), &QQmlEngine::warnings, [&](const QList<QQmlError> &l) { for (auto &e : l) if (e.toString().contains("DriveWatts") || e.toString().contains("wattsPos") || e.toString().contains("loop")) bad << e.toString(); });
        w.setResizeMode(QQuickWidget::SizeRootObjectToView); w.resize(1100, 64); w.setSource(QUrl::fromLocalFile(QStringLiteral(LYRA_QML) + "/TxPanel.qml")); w.show(); app.processEvents(); CHECK(w.status() == QQuickWidget::Ready); for (auto &e : w.errors()) std::printf("      %s\n", qPrintable(e.toString())); if (!w.rootObject()) return 1;
        QQuickItem *dr = nullptr, *tu = nullptr; std::function<void(QQuickItem *)> walk = [&](QQuickItem *i) { const QString h = i->property("helpTitle").toString(); if (h == "Drive") dr = i; if (h == "Tune drive") tu = i; for (auto *k : i->childItems()) walk(k); }; walk(w.rootObject()); CHECK(dr && tu); if (!dr || !tu) return 1;
        auto texts = [&] { QStringList l; std::function<void(QQuickItem *)> f = [&](QQuickItem *i) { const QString s = i->property("text").toString(); if (i->isVisible() && (s.endsWith(" W") || s.endsWith(" %"))) l << s; for (auto *k : i->childItems()) f(k); }; f(w.rootObject()); return l.join('|'); };
        auto drag = [&](QQuickItem *s, double v) { s->setProperty("value", v); QMetaObject::invokeMethod(s, "moved"); app.processEvents(); };
        auto wheel = [&](QQuickItem *s, int dy, Qt::KeyboardModifiers m = {}) { const QPointF p = s->mapToScene(QPointF(s->width() / 2, s->height() / 2)); QWheelEvent e(p, w.mapToGlobal(p), {}, {0, dy}, Qt::NoButton, m, Qt::NoScrollPhase, false); QApplication::sendEvent(&w, &e); app.processEvents(); };
        auto pos = [](QQuickItem *s) { return s->property("value").toDouble(); };
        std::printf("      %s\n", qPrintable(texts())); CHECK(texts() == "14 %|8 %" && pos(dr) == 14 && pos(tu) == 8); drag(dr, 20); drag(tu, 12); CHECK(st.raw == 51 && pr.p == 12); wheel(dr, 120); wheel(tu, -120); CHECK(st.raw == 54 && pr.p == 11); drag(dr, 14); drag(tu, 8);   // percent, as always
        const int s0 = st.sets, p0 = pr.sets, r0 = st.raw; on = true; d.refresh(); app.processEvents(); std::printf("      %s  slider at %.1f and %.1f\n", qPrintable(texts()), pos(dr), pos(tu)); CHECK(st.sets == s0 && pr.sets == p0 && st.raw == r0 && pr.p == 8);      // switching over sets nothing
        CHECK(texts().contains("10.") && texts().endsWith("2.8 W") && std::fabs(pos(dr) - d.ofRaw(r0) * 100 / d.top()) < 0.01);
        drag(dr, 50); CHECK(std::fabs(d.ofRaw(st.raw) - 9.1) < 0.3); drag(tu, 5.2 * 100 / d.top()); CHECK(pr.p == 10); int was = st.raw; wheel(dr, 120); CHECK(st.raw > was && d.ofRaw(st.raw) - d.ofRaw(was) < 1.1); was = pr.p; wheel(tu, 120); CHECK(pr.p == was + 1); wheel(tu, -120); CHECK(pr.p == was); drag(dr, 0); CHECK(st.raw == 0 && texts().startsWith("0.0 W")); drag(dr, 100); CHECK(std::fabs(d.ofRaw(st.raw) - 18.2) < 0.01);
        if (argc > 1) w.grabFramebuffer().save(QString(argv[1]) + "_tx.png");
        top = 10; d.refresh(); app.processEvents(); was = st.raw; CHECK(pos(dr) == 100 && texts().startsWith("18.2 W") && st.raw == was); drag(dr, 50); CHECK(std::fabs(d.ofRaw(st.raw) - 5) < 0.3);      // set above the slider's end
        top = 0; t = table(k10); d.refresh(); app.processEvents(); std::printf("      10 m: %s\n", qPrintable(texts())); drag(dr, 5 * 100 / d.top()); CHECK(std::fabs(st.raw / 2.55 - 32.5) < 1.5);                       // 5 W on another band
        const int r1 = st.raw, p1 = pr.p; t = {}; d.refresh(); app.processEvents(); CHECK(st.raw == r1 && pr.p == p1 && !texts().contains("W") && pos(dr) == std::round(r1 / 2.55) && pos(tu) == p1); drag(tu, 9); CHECK(pr.p == 9 && pos(tu) == 9);   // not measured: percent again
        for (auto &b : bad) std::printf("      %s\n", qPrintable(b)); CHECK(bad.isEmpty());
    }
    std::printf(g_fail ? "test_drive_watts: %d FAILURE(S)\n" : "test_drive_watts: ALL PASS\n", g_fail); return g_fail ? 1 : 0;
}
#include "test_drive_watts.moc"
