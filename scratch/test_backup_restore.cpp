// A backup made in a side-by-side test copy, restored into normal Lyra.
#include "backup.h"
#include <QCoreApplication>
#include <QFile>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <cstdio>
static int fails = 0;
#define CHECK(x) do { const bool ok_ = (x); if (!ok_) ++fails; std::printf("%s  %s\n", ok_ ? "ok  " : "FAIL", #x); } while (0)
static QString data() { return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation); }
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    QTemporaryDir tmp;
    QStandardPaths::setTestModeEnabled(true);
    QSettings::setDefaultFormat(QSettings::IniFormat);          // never the registry
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, tmp.path());
    QCoreApplication::setOrganizationName("LyraBackupTest");
    const QString file = tmp.filePath("b.lyra");
    QCoreApplication::setApplicationName("Lyra-Copy");
    { QSettings s; s.setValue("tx/drivePct", 42); s.setValue("testCopy/imported", true);
      s.setValue("clips/dir", data() + "/clips"); s.setValue("recorder/dir", "D:/Rec"); }
    CHECK(lyra::backup::exportToFile(file, "x"));
    const QSet<QString> all = lyra::backup::sectionsPresentInFile(file);
    // An older file that still carries the bookkeeping.
    { QSettings f(file, QSettings::IniFormat); CHECK(!f.contains("testCopy/imported"));
      f.setValue("testCopy/again", true); }
    QCoreApplication::setApplicationName("Lyra-Normal");
    { QSettings s; s.setValue("tx/drivePct", 10); s.setValue("clips/dir", "E:/mine"); }
    CHECK(lyra::backup::restoreFromFile(file, all) > 0);
    { QSettings s; CHECK(s.value("tx/drivePct").toInt() == 42);
      CHECK(s.value("clips/dir").toString() == "E:/mine");
      CHECK(s.value("recorder/dir").toString() == "D:/Rec");
      CHECK(!s.contains("testCopy/imported") && !s.contains("testCopy/again")); }
    // Its own backup, and a folder the operator chose, come back.
    for (const QString &d : {data() + "/clips", QString("F:/voice")}) {
        { QSettings s; s.setValue("clips/dir", d); }
        lyra::backup::exportToFile(file);
        { QSettings s; s.setValue("clips/dir", "E:/other"); }
        lyra::backup::restoreFromFile(file, all);
        CHECK(QSettings().value("clips/dir").toString() == d);
    }
    std::printf("test_backup_restore: %s\n", fails ? "FAILED" : "ALL PASS");
    return fails ? 1 : 0;
}
