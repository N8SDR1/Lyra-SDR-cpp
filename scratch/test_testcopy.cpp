// First start of a test copy: settings and files come over once, the normal
// Lyra's own settings and files are never changed.
#include "testcopy.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSettings>
#include <QTemporaryDir>
#include <cstdio>

static int fails = 0;
#define CHECK(x) do { const bool ok_ = (x); if (!ok_) ++fails; \
    std::printf("%s  %s\n", ok_ ? "ok  " : "FAIL", #x); } while (0)
static void put(const QString &f, const QByteArray &d) {
    QDir().mkpath(QFileInfo(f).absolutePath());
    QFile o(f); if (o.open(QIODevice::WriteOnly)) o.write(d);
}
static QByteArray get(const QString &f) {
    QFile i(f); return i.open(QIODevice::ReadOnly) ? i.readAll() : QByteArray();
}
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    QTemporaryDir t; const QString r = t.path();
    lyra::testcopy::Paths p{r + "/N", r + "/T", r + "/NP", r + "/TP"};
    const QString ni = r + "/n.ini", ti = r + "/t.ini";
    {
        QSettings n(ni, QSettings::IniFormat);
        n.setValue("a/text", "K\u00f6ln, x"); n.setValue("a/blob", QByteArray("\0\1\xff", 3));
        n.setValue("a/list", QStringList{"1", "2"}); n.setValue("a/num", 3.25);
        n.setValue("clips/dir", r + "/myclips"); n.setValue("recorder/autoPrune", true);
        n.setValue("hw/autoStartOnLaunch", true); n.setValue("tx/psArmed", true);
        n.setValue("app/factoryResetPending", true);
    }
    put(r + "/N/snapshots/s.ini", "snap"); put(r + "/N/fftw/w", "w");
    put(r + "/N/logs/lyra-log.txt", "l"); put(r + "/N/Recordings/big.wav", "b");
    put(r + "/myclips/cq.wav", "cq"); put(r + "/NP/noise.json", "np");
    const QByteArray before = get(ni);
    {
        QSettings n(ni, QSettings::IniFormat), s(ti, QSettings::IniFormat);
        CHECK(lyra::testcopy::importSettings(n, s, p) == 9);
        CHECK(s.value("a/text") == n.value("a/text"));
        CHECK(s.value("a/blob").toByteArray() == QByteArray("\0\1\xff", 3));
        CHECK(s.value("a/list").toStringList().size() == 2);
        CHECK(s.value("a/num").toDouble() == 3.25);
        CHECK(s.value("clips/dir").toString() == r + "/T/clips");
        CHECK(!s.value("recorder/autoPrune").toBool());
        CHECK(!s.value("hw/autoStartOnLaunch").toBool());
        CHECK(!s.value("tx/psArmed").toBool());
        CHECK(!s.contains("app/factoryResetPending"));
    }
    CHECK(get(r + "/T/snapshots/s.ini") == "snap");
    CHECK(get(r + "/T/clips/cq.wav") == "cq");
    CHECK(get(r + "/TP/noise.json") == "np");
    CHECK(!QDir(r + "/T/fftw").exists() && !QDir(r + "/T/logs").exists()
          && !QDir(r + "/T/Recordings").exists());
    {   // second start: the tester's own changes stay
        QSettings n(ni, QSettings::IniFormat), s(ti, QSettings::IniFormat);
        s.setValue("a/num", 9);
        CHECK(lyra::testcopy::importSettings(n, s, p) == -1);
        CHECK(s.value("a/num").toInt() == 9);
    }
    {   // asked for again: normal settings win, test-only ones stay
        put(r + "/T/snapshots/s.ini", "old"); put(r + "/T/clips/cq.wav", "mine");
        QSettings n(ni, QSettings::IniFormat), s(ti, QSettings::IniFormat);
        s.setValue("only/here", 5); s.setValue("tx/psArmed", true);
        CHECK(lyra::testcopy::importSettings(n, s, p, true) == 9);
        CHECK(s.value("a/num").toDouble() == 3.25);
        CHECK(s.value("only/here").toInt() == 5);
        CHECK(!s.value("tx/psArmed").toBool());
        CHECK(!s.value("hw/autoStartOnLaunch").toBool());
        CHECK(s.value("clips/dir").toString() == r + "/T/clips");
        CHECK(get(r + "/T/snapshots/s.ini") == "snap");
        CHECK(!QFile::exists(r + "/T/snapshots/s.ini.new"));
        CHECK(get(r + "/T/clips/cq.wav") == "mine");
    }
    CHECK(get(ni) == before);                       // normal Lyra untouched
    CHECK(get(r + "/myclips/cq.wav") == "cq");
    {   // no normal Lyra on this PC
        QSettings n(r + "/none.ini", QSettings::IniFormat), s(r + "/t2.ini", QSettings::IniFormat);
        CHECK(lyra::testcopy::importSettings(n, s, p) == -1);
        CHECK(s.allKeys().isEmpty());
    }
    std::printf("test_testcopy: %s\n", fails ? "FAILED" : "ALL PASS");
    return fails ? 1 : 0;
}
