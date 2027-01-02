#include "testcopy.h"

#include <QCoreApplication>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QSettings>
#include <QStandardPaths>

namespace lyra::testcopy {

namespace {
// Big or per-run folders that must not be copied.
bool skipped(const QString &rel) {
    const QString top = rel.section(QLatin1Char('/'), 0, 0).toLower();
    return top.startsWith(QLatin1String("fftw")) || top == QLatin1String("logs")
        || top == QLatin1String("recordings") || top == QLatin1String("clips");
}

void copyTree(const QString &from, const QString &to, bool skipBig,
              bool overwrite) {
    if (from.isEmpty() || to.isEmpty() || !QDir(from).exists()) return;
    const QDir src(from);
    QDirIterator it(from, QDir::Files | QDir::Hidden,
                    QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString file = it.next();
        const QString rel = src.relativeFilePath(file);
        if (skipBig && skipped(rel)) continue;
        const QString dst = QDir(to).filePath(rel);
        QDir().mkpath(QFileInfo(dst).absolutePath());
        if (QFile::exists(dst)) {
            if (!overwrite) continue;
            // Copy beside it first, so a failed copy loses nothing.
            const QString tmp = dst + QStringLiteral(".new");
            QFile::remove(tmp);
            if (!QFile::copy(file, tmp)) continue;
            QFile::remove(dst);
            QFile::rename(tmp, dst);
        } else {
            QFile::copy(file, dst);
        }
    }
}
}  // namespace

int importSettings(QSettings &normal, QSettings &test, const Paths &p,
                   bool again) {
    normal.setFallbacksEnabled(false);
    test.setFallbacksEnabled(false);
    if (!again && !test.allKeys().isEmpty()) return -1;
    const QStringList keys = normal.allKeys();
    if (keys.isEmpty()) return -1;
    for (const QString &k : keys)
        test.setValue(k, normal.value(k));

    // Voice clips get their own folder, so deleting one here leaves the
    // normal Lyra's alone.
    const QString clipsFrom =
        normal.value(QStringLiteral("clips/dir"),
                     p.normalData + QStringLiteral("/clips")).toString();
    const QString clipsTo = p.testData + QStringLiteral("/clips");
    test.setValue(QStringLiteral("clips/dir"), clipsTo);
    // Recordings share one folder: never tidy it up from here.
    test.setValue(QStringLiteral("recorder/autoPrune"), false);
    // Wait for Start, and start without a leftover crash or reset mark.
    test.setValue(QStringLiteral("hw/autoStartOnLaunch"), false);
    test.remove(QStringLiteral("app/factoryResetPending"));
    // PureSignal starts off, so the first key-down is a plain one.
    test.setValue(QStringLiteral("tx/psArmed"), false);
    test.setValue(QStringLiteral("testCopy/imported"), true);
    test.sync();

    copyTree(p.normalData, p.testData, true, again);
    copyTree(clipsFrom, clipsTo, false, false);
    copyTree(p.normalProfiles, p.testProfiles, false, again);
    return int(keys.size());
}

bool isTestCopy() {
    return QCoreApplication::applicationName() != QLatin1String("Lyra-cpp");
}

void runOnFirstStart() {
    const QString name = QCoreApplication::applicationName();
    const QString normalName = QStringLiteral("Lyra-cpp");
    if (!isTestCopy()) return;
    const QString org = QCoreApplication::organizationName();
    const QString data =
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    const QString local =
        QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)
        + QLatin1Char('/') + org + QLatin1Char('/');
    Paths p;
    p.testData = data;
    p.normalData = QFileInfo(data).absolutePath() + QLatin1Char('/') + normalName;
    p.normalProfiles = local + normalName + QStringLiteral("/profiles");
    p.testProfiles = local + name + QStringLiteral("/profiles");
    QSettings normal(org, normalName);
    QSettings test;
    const QString againKey = QLatin1String(kAgainKey);
    const bool again = test.value(againKey, false).toBool();
    if (again) test.remove(againKey);   // once, even if the copy fails
    const int n = importSettings(normal, test, p, again);
    if (n >= 0)
        qInfo("[test-copy] brought over %d settings from the normal Lyra", n);
}

}  // namespace lyra::testcopy
