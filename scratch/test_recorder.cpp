// Lyra-cpp — Session Recorder (#201) Stage 1 unit test.
//
// Drives RecorderEngine headlessly (no event loop needed — the record path
// runs on the writer thread + finalize on stop()).  Verifies:
//   * streaming WAV headers are valid (RIFF/WAVE/data sizes patched),
//   * mono record → 1-channel WAV, exact frame count,
//   * stereo (recordTx) record from a mono feed → 1-channel WAV,
//   * size-based auto-split → multiple numbered files, frames sum correct,
//   * session.json manifest (audio[] + snapshot metadata) is written & parses.
//
// Qt Core only; QSettings isolated to a temp INI.  EXCLUDE_FROM_ALL.
// Build + run:  cmake --build build --target test_recorder

#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>
#include <QTemporaryDir>
#include <QThread>

#include <cstdio>
#include <cmath>
#include <cstring>
#include <thread>
#include <vector>

#include "recorder/RecorderEngine.h"

using namespace lyra::recorder;

static int g_fail = 0;
#define CHECK(cond) do { \
    if (!(cond)) { std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); ++g_fail; } \
} while (0)

// Minimal WAV header reader for verification.
struct WavInfo { bool ok=false; int channels=0; int rate=0; quint32 dataBytes=0; qint64 fileSize=0; };

static quint32 rd32(const unsigned char *p) {
    return quint32(p[0]) | (quint32(p[1])<<8) | (quint32(p[2])<<16) | (quint32(p[3])<<24);
}
static quint16 rd16(const unsigned char *p) { return quint16(p[0]) | (quint16(p[1])<<8); }

static WavInfo readWav(const QString &path) {
    WavInfo w;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return w;
    const QByteArray b = f.readAll();
    w.fileSize = b.size();
    if (b.size() < 44) return w;
    const auto *u = reinterpret_cast<const unsigned char*>(b.constData());
    if (std::memcmp(u, "RIFF", 4) != 0) return w;
    if (std::memcmp(u+8, "WAVE", 4) != 0) return w;
    if (std::memcmp(u+12, "fmt ", 4) != 0) return w;
    w.channels  = rd16(u+22);
    w.rate      = int(rd32(u+24));
    if (std::memcmp(u+36, "data", 4) != 0) return w;
    w.dataBytes = rd32(u+40);
    w.ok = true;
    return w;
}

// Feed `frames` mono float frames in small blocks, giving the writer thread
// room to stay ahead of the ring (deterministic — no drops).
static void feedMono(RecorderEngine &e, int frames) {
    std::vector<float> blk(8192);
    for (size_t i = 0; i < blk.size(); ++i) blk[i] = 0.25f * float((i % 100) - 50) / 50.0f;
    int done = 0;
    while (done < frames) {
        const int n = std::min<int>(int(blk.size()), frames - done);
        e.feedAudio(blk.data(), n, 1);
        done += n;
        QThread::usleep(400);   // let the writer drain
    }
}

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);

    QTemporaryDir tmp;
    CHECK(tmp.isValid());
    // Isolate QSettings to a temp INI so we don't touch the real registry.
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, tmp.path());
    QCoreApplication::setOrganizationName(QStringLiteral("LyraTest"));
    QCoreApplication::setApplicationName(QStringLiteral("recorder_test"));

    const QString recRoot = QDir(tmp.path()).filePath(QStringLiteral("rec"));

    // ── Test 1: mono, no split, exact frame count + manifest + snapshot ──
    {
        RecorderEngine e;
        RecorderConfig c = e.config();
        c.path = recRoot; c.recordTx = false; c.snapshotsOn = false;
        c.splitMinutes = 0; c.splitMB = 0; c.hardLimitMin = 0;
        c.capMB = 0; c.audioRateHz = 48000;
        e.setConfig(c);

        CHECK(e.start(14074000, QStringLiteral("USB")));
        CHECK(e.isRecording());
        const QString dir = e.sessionDir();
        CHECK(dir.contains(QStringLiteral("14074kHz_USB")));

        // A snapshot metadata entry (Stage-2 path is UI; here we exercise the
        // manifest hook directly).
        const QString snap = e.reserveSnapshotFile();
        CHECK(snap.endsWith(QStringLiteral("snap_0001.png")));
        e.noteSnapshot(snap, 14074000, QStringLiteral("USB"));

        const int frames = 100000;             // ~2.08 s @48k mono
        feedMono(e, frames);
        e.stop();
        CHECK(!e.isRecording());

        const QString wav = QDir(dir).filePath(QStringLiteral("audio_001.wav"));
        WavInfo w = readWav(wav);
        CHECK(w.ok);
        CHECK(w.channels == 1);
        CHECK(w.rate == 48000);
        CHECK(w.dataBytes == quint32(frames) * 1u * 4u);
        CHECK(w.fileSize == qint64(44) + w.dataBytes);   // header + data

        // Manifest
        QFile mf(QDir(dir).filePath(QStringLiteral("session.json")));
        CHECK(mf.open(QIODevice::ReadOnly));
        const QJsonObject root = QJsonDocument::fromJson(mf.readAll()).object();
        CHECK(root["source"].toString() == QStringLiteral("rx"));
        CHECK(qRound(root["freqHz"].toDouble()) == 14074000);
        CHECK(root["mode"].toString() == QStringLiteral("USB"));
        const QJsonArray audio = root["audio"].toArray();
        CHECK(audio.size() == 1);
        CHECK(audio[0].toObject()["channels"].toInt() == 1);
        CHECK(qRound(audio[0].toObject()["frames"].toDouble()) == frames);
        const QJsonArray snaps = root["snapshots"].toArray();
        CHECK(snaps.size() == 1);
        CHECK(snaps[0].toObject()["file"].toString() == QStringLiteral("snap_0001.png"));
    }

    // ── Test 2: recordTx still writes one mono file, frames match ──
    {
        RecorderEngine e;
        RecorderConfig c = e.config();
        c.path = recRoot; c.recordTx = true; c.snapshotsOn = false;
        c.splitMinutes = 0; c.splitMB = 0; c.hardLimitMin = 0; c.capMB = 0;
        e.setConfig(c);

        CHECK(e.start(7040000, QStringLiteral("LSB")));
        const QString dir = e.sessionDir();
        const int frames = 60000;
        feedMono(e, frames);                    // mono in
        e.stop();

        WavInfo w = readWav(QDir(dir).filePath(QStringLiteral("audio_001.wav")));
        CHECK(w.ok);
        CHECK(w.channels == 1);
        CHECK(w.dataBytes == quint32(frames) * 4u);
    }

    // ── Test 2b: RX, then the operator's over, then RX → one line, in order ──
    {
        RecorderEngine e;
        RecorderConfig c = e.config();
        c.path = recRoot; c.recordTx = true; c.snapshotsOn = false;
        c.splitMinutes = 0; c.splitMB = 0; c.hardLimitMin = 0; c.capMB = 0;
        c.recordTrimDb = -6.0;
        e.setConfig(c);
        e.setAfGainDb(20.0);                  // must not reach the TX level
        CHECK(e.start(3630000, QStringLiteral("LSB")));
        const QString dir = e.sessionDir();
        std::vector<double> rx(2 * 480, 1.0), tx(480, 0.5);
        auto run = [&](bool keyed) {
            for (int i = 0; i < 20; ++i) {
                if (keyed) e.feedTxMono(tx.data(), 480);
                else       e.feedAudioDoubles(rx.data(), 480, 2);
                QThread::usleep(300);
            }
        };
        run(false); run(true); run(false);
        e.stop();
        QFile f(QDir(dir).filePath(QStringLiteral("audio_001.wav")));
        CHECK(f.open(QIODevice::ReadOnly));
        const QByteArray b = f.readAll();
        CHECK(b.size() == 44 + 3 * 9600 * 4);
        const auto *v = reinterpret_cast<const float *>(b.constData() + 44);
        const float g = 0.501187f;            // -6 dB
        bool ok = b.size() == 44 + 3 * 9600 * 4;
        for (int i = 0; ok && i < 3 * 9600; ++i) {
            const float want = i / 9600 == 1 ? 0.5f * g : 0.1f * g;
            ok = std::abs(v[i] - want) < 1e-4f;
        }
        CHECK(ok);
    }

    // ── Test 2c: both threads feeding at once never tears a block ──
    {
        RecorderEngine e;
        RecorderConfig c = e.config();
        c.path = recRoot; c.recordTx = true; c.recordTrimDb = 0.0;
        c.snapshotsOn = false; c.hardLimitMin = 0; c.capMB = 0;
        e.setConfig(c); e.setAfGainDb(0.0);
        CHECK(e.start(3630000, QStringLiteral("LSB")));
        const QString dir = e.sessionDir();
        auto feed = [&](double val) {
            std::vector<double> m(64, val);
            for (int i = 0; i < 6000; ++i) {
                e.feedTxMono(m.data(), 64);
                if (i % 50 == 0) QThread::msleep(1);
            }
        };
        std::thread a(feed, 0.25), b2(feed, 0.75);
        a.join(); b2.join();
        e.stop();
        QFile f(QDir(dir).filePath(QStringLiteral("audio_001.wav")));
        CHECK(f.open(QIODevice::ReadOnly));
        const QByteArray b = f.readAll();
        const int n = int((b.size() - 44) / 4);
        const auto *v = reinterpret_cast<const float *>(b.constData() + 44);
        bool ok = n > 64 * 6000 && n % 64 == 0;
        for (int i = 0; ok && i < n; ++i)
            ok = (v[i] == 0.25f || v[i] == 0.75f) && v[i] == v[i - i % 64];
        CHECK(ok);
    }

    // ── Test 3: size-based auto-split → 2 files, frames sum correct ──
    {
        RecorderEngine e;
        RecorderConfig c = e.config();
        c.path = recRoot; c.recordTx = false; c.snapshotsOn = false;
        c.splitMinutes = 0; c.splitMB = 1;      // 1 MB mono = 262144 frames
        c.hardLimitMin = 0; c.capMB = 0;
        e.setConfig(c);

        CHECK(e.start(21074000, QStringLiteral("USB")));
        const QString dir = e.sessionDir();
        const int frames = 300000;              // > 262144 → splits
        feedMono(e, frames);
        e.stop();

        QFile mf(QDir(dir).filePath(QStringLiteral("session.json")));
        CHECK(mf.open(QIODevice::ReadOnly));
        const QJsonObject root = QJsonDocument::fromJson(mf.readAll()).object();
        const QJsonArray audio = root["audio"].toArray();
        CHECK(audio.size() == 2);
        qint64 sum = 0;
        for (const auto &v : audio) sum += qRound64(v.toObject()["frames"].toDouble());
        CHECK(sum == frames);
        // Both files present on disk.
        CHECK(QFile::exists(QDir(dir).filePath(QStringLiteral("audio_001.wav"))));
        CHECK(QFile::exists(QDir(dir).filePath(QStringLiteral("audio_002.wav"))));
    }

    // ── Test 4: snapshot rate limits, and a real two-a-second cadence ──
    {
        RecorderEngine e;
        RecorderConfig c = e.config();
        c.path = recRoot; c.recordTx = false; c.snapshotsOn = true;
        c.snapshotsPerMin = 5.0;
        c.splitMinutes = 0; c.splitMB = 0; c.hardLimitMin = 0; c.capMB = 0;
        e.setConfig(c);
        e.setSnapshotsPerMin(500);
        CHECK(e.snapshotsPerMin() == 120);
        e.setSnapshotsPerMin(0);
        CHECK(e.snapshotsPerMin() == 1);
        e.setSnapshotsPerMin(120);

        int due = 0;
        QObject::connect(&e, &RecorderEngine::snapshotDue, [&due] { ++due; });
        CHECK(e.start(7200000, QStringLiteral("LSB")));
        QElapsedTimer t; t.start();
        while (t.elapsed() < 5250)
            QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
        e.stop();
        // One at the start, then every 500 ms (the timer may drift 5%).
        std::printf("  120/min: %d snapshots in 5.25 s\n", due);
        CHECK(due >= 10 && due <= 12);
    }

    // ── Test 5: saving audio that was already received ──
    {
        RecorderEngine e;
        RecorderConfig c = e.config();
        c.path = recRoot; c.recordTx = false; c.snapshotsOn = false;
        c.splitMinutes = 0; c.splitMB = 0; c.hardLimitMin = 0; c.capMB = 0;
        c.recordTrimDb = -6.0;
        e.setConfig(c);
        QStringList saved, errors;
        QObject::connect(&e, &RecorderEngine::clipSaved,
                         [&](const QString &d, double) { saved << d; });
        QObject::connect(&e, &RecorderEngine::error,
                         [&](const QString &m) { errors << m; });
        auto wait = [&](int n) {
            QElapsedTimer t; t.start();
            while (saved.size() < n && t.elapsed() < 5000)
                QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
        };
        CHECK(!e.saveClip({}, 48000, 7200000, QStringLiteral("LSB")));
        CHECK(errors.size() == 1);

        // Twice in the same second, while a recording is running.
        CHECK(e.start(7200000, QStringLiteral("LSB")));
        std::vector<float> a(48000 * 3, 0.5f);
        CHECK(e.saveClip(a, 48000, 7200000, QStringLiteral("LSB")));
        CHECK(e.saveClip(a, 48000, 7200000, QStringLiteral("LSB")));
        wait(2);
        CHECK(e.isRecording());
        const QString live = e.sessionDir();
        e.stop();
        CHECK(saved.size() == 2 && saved.value(0) != saved.value(1));
        CHECK(!saved.contains(live));
        for (const QString &d : saved) {
            const QString wav = QDir(d).filePath(QStringLiteral("audio_001.wav"));
            const WavInfo w = readWav(wav);
            CHECK(w.ok && w.channels == 1 && w.rate == 48000);
            CHECK(w.dataBytes == 48000u * 3u * 4u);
            QFile f(wav); CHECK(f.open(QIODevice::ReadOnly));
            f.seek(f.size() - 4);
            float v = 0; const QByteArray b = f.read(4);
            if (b.size() == 4) std::memcpy(&v, b.constData(), 4);
            CHECK(std::fabs(v - 0.25059f) < 0.0005f);       // record gain -6 dB
            QFile j(QDir(d).filePath(QStringLiteral("session.json")));
            CHECK(j.open(QIODevice::ReadOnly));
            const QJsonObject o = QJsonDocument::fromJson(j.readAll()).object();
            CHECK(o["durationSec"].toInt() == 3);
            CHECK(o["freqHz"].toDouble() == 7200000.0);
        }
        // Over the storage limit: refused, nothing written.
        c.capMB = 1; e.setConfig(c);
        CHECK(!e.saveClip(a, 48000, 7200000, QStringLiteral("LSB")));
        CHECK(errors.size() == 2);
    }

    // ── Auto-delete oldest: only our own, un-renamed, finished sessions ──
    // The folder has accents, as in C:\Users\José.
    {
        const QString root = QDir(tmp.path()).filePath(
            QString::fromUtf8("Jos\xc3\xa9 \xd0\x96"));
        auto make = [&](const QString &name, bool manifest) {
            const QString d = QDir(root).filePath(name);
            QDir().mkpath(d);
            QFile a(QDir(d).filePath(QStringLiteral("audio_001.wav")));
            CHECK(a.open(QIODevice::WriteOnly));
            a.write(QByteArray(400 * 1024, 'x'));
            if (manifest) {
                QFile j(QDir(d).filePath(QStringLiteral("session.json")));
                CHECK(j.open(QIODevice::WriteOnly));
                j.write("{}");
            }
        };
        const QString oldest  = QStringLiteral("2024-01-01_120000_3630kHz_LSB");
        const QString busy    = QStringLiteral("2024-01-02_120000_3630kHz_LSB");
        const QString clip    = QStringLiteral("2024-01-03_120000_3630kHz_LSB_replay2");
        const QString newer   = QStringLiteral("2024-01-04_120000_3630kHz_LSB");
        const QString renamed = QStringLiteral("2023-01-01 first QSO with José");
        const QString noJson  = QStringLiteral("2023-01-01_120000_3630kHz_LSB");
        for (const QString &n : {oldest, busy, clip, newer, renamed}) make(n, true);
        make(noJson, false);

        RecorderEngine e;
        QStringList gone; int told = 0;
        e.setRemover([&](const QString &d) {
            gone << QDir(d).dirName();
            return QDir(d).removeRecursively();
        });
        e.setInUseProbe([&](const QString &d) { return QDir(d).dirName() == busy; });
        QObject::connect(&e, &RecorderEngine::oldSessionsRemoved,
                         [&](int n) { told += n; });
        RecorderConfig c = e.config();
        c.path = root; c.snapshotsOn = false; c.hardLimitMin = 0;
        c.capMB = 2;                       // 2.34 MB there now

        c.autoPrune = false; e.setConfig(c);
        CHECK(!e.start(3630000, QStringLiteral("LSB")));     // off: refuse
        CHECK(gone.isEmpty());

        c.autoPrune = true; e.setConfig(c);
        CHECK(e.start(3630000, QStringLiteral("LSB")));
        const QString live = e.sessionDir();
        feedMono(e, 48000);
        e.stop();
        CHECK(gone == QStringList{oldest});                  // just enough
        CHECK(told == 1);
        CHECK(readWav(QDir(live).filePath(QStringLiteral("audio_001.wav"))).ok);

        c.capMB = 1; e.setConfig(c);                         // cannot fit
        CHECK(e.recordingsSizeBytes() > 1024 * 1024);
        e.start(3630000, QStringLiteral("LSB"));
        e.stop();
        CHECK(gone.contains(clip));
        CHECK(!gone.contains(busy) && !gone.contains(renamed)
              && !gone.contains(noJson));
        CHECK(QDir(root).exists(renamed));
    }

    if (g_fail == 0) std::printf("test_recorder: ALL PASS\n");
    else             std::printf("test_recorder: %d FAILURE(S)\n", g_fail);
    return g_fail == 0 ? 0 : 1;
}
