// Lyra-cpp — Session Recorder (#201), Stage 5: offline MP4 converter impl.

#include "recorder/SessionConverter.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QSettings>
#include <QStandardPaths>
#include <QTextStream>

#ifdef Q_OS_WIN
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  include <windows.h>
#endif

namespace lyra::recorder {

SessionConverter::SessionConverter(QObject *parent) : QObject(parent) {}

SessionConverter::~SessionConverter() {
    if (proc_) {
        proc_->disconnect(this);
        if (proc_->state() != QProcess::NotRunning) {
            proc_->kill();
            proc_->waitForFinished(2000);
        }
    }
    cleanupTemps();
}

// ── ffmpeg resolution ────────────────────────────────────────────────────────
QString SessionConverter::ffmpegPath() const {
    // 1) explicit operator-configured path.
    const QString cfg =
        QSettings().value(QStringLiteral("recorder/ffmpegPath")).toString();
    if (!cfg.isEmpty() && QFileInfo(cfg).isExecutable())
        return cfg;
    // 2) alongside lyra.exe.
    const QString beside =
        QDir(QCoreApplication::applicationDirPath()).filePath(
#ifdef Q_OS_WIN
            QStringLiteral("ffmpeg.exe"));
#else
            QStringLiteral("ffmpeg"));
#endif
    if (QFileInfo(beside).isExecutable())
        return beside;
    // 3) on PATH.
    const QString onPath = QStandardPaths::findExecutable(QStringLiteral("ffmpeg"));
    return onPath;   // "" if not found
}

void SessionConverter::setFfmpegPath(const QString &path) {
    QSettings().setValue(QStringLiteral("recorder/ffmpegPath"), path);
    emit ffmpegPathChanged();
}

// ── convert ──────────────────────────────────────────────────────────────────
bool SessionConverter::convert(const QString &sessionDir) {
    if (busy_) {
        emit error(tr("A conversion is already running."));
        return false;
    }
    if (txActive_ && txActive_()) {
        emit error(tr("Can't convert while transmitting — unkey first, then "
                      "Convert."));
        return false;
    }
    const QString ff = ffmpegPath();
    if (ff.isEmpty()) {
        emit error(tr("ffmpeg was not found.  Set its path in "
                      "Settings → Recording, or put ffmpeg.exe next to Lyra."));
        return false;
    }
    QDir d(sessionDir);
    if (!d.exists()) {
        emit error(tr("Session folder not found: %1").arg(sessionDir));
        return false;
    }

    const QStringList audio =
        d.entryList({QStringLiteral("audio_*.wav")}, QDir::Files, QDir::Name);
    if (audio.isEmpty()) {
        emit error(tr("No recorded audio in this session."));
        return false;
    }
    const QStringList snaps =
        d.entryList({QStringLiteral("snap_*.png")}, QDir::Files, QDir::Name);

    // Duration (progress %) + the per-snapshot capture times from the manifest
    // — so each still lands on the video timeline at the moment it was actually
    // taken (accurate audio sync), not just evenly spaced.
    durationSec_ = 0.0;
    QStringList shotFiles;   // relative snap file names, in manifest order
    QList<double> shotOffs;  // capture time (s) of each, from offsetSec
    {
        QFile mf(d.filePath(QStringLiteral("session.json")));
        if (mf.open(QIODevice::ReadOnly)) {
            const auto doc = QJsonDocument::fromJson(mf.readAll());
            if (doc.isObject()) {
                const QJsonObject root = doc.object();
                durationSec_ = root.value(QStringLiteral("durationSec")).toDouble();
                for (const QJsonValue &v : root.value(QStringLiteral("snapshots"))
                                               .toArray()) {
                    const QJsonObject s = v.toObject();
                    const QString fn = s.value(QStringLiteral("file")).toString();
                    if (fn.isEmpty() || !QFileInfo(d.filePath(fn)).exists())
                        continue;   // any gap → fall back to even spacing
                    shotFiles << fn;
                    shotOffs  << s.value(QStringLiteral("offsetSec")).toDouble();
                }
                // Only trust the timeline if it covers every PNG on disk.
                if (shotFiles.size() != snaps.size()) {
                    shotFiles.clear();
                    shotOffs.clear();
                }
            }
        }
    }

    auto fwd = [](const QString &p) {
        // concat demuxer wants forward slashes + single-quoted paths.
        QString s = QDir::fromNativeSeparators(p);
        s.replace(QLatin1Char('\''), QStringLiteral("'\\''"));
        return s;
    };
    auto writeList = [&](const QString &name, const QString &content) -> QString {
        const QString path = d.filePath(name);
        QFile f(path);
        if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text))
            return QString();
        QTextStream ts(&f);
        ts << content;
        f.close();
        return path;
    };

    // Audio concat list (one entry works too — uniform path).
    QString aContent;
    for (const QString &a : audio)
        aContent += QStringLiteral("file '%1'\n")
                        .arg(fwd(QFileInfo(d.filePath(a)).absoluteFilePath()));
    const QString aList = writeList(QStringLiteral(".mp4_alist.txt"), aContent);
    if (aList.isEmpty()) {
        emit error(tr("Couldn't write the converter work file (disk full or "
                      "read-only folder?)."));
        return false;
    }
    tempFiles_.clear();
    tempFiles_ << aList;

    const bool video = !snaps.isEmpty();
    QStringList args{QStringLiteral("-y")};
    // Safety limiter for the AAC export.  The WAV is float and keeps any
    // peak above full scale; AAC would clip it.  Ceiling -1 dBFS (room for
    // the encoder's own overshoot), fast attack, no make-up gain, so audio
    // below the ceiling passes through unchanged.
    const QString limiter = QStringLiteral(
        "alimiter=limit=0.891:attack=5:release=50:level=0");
    if (video) {
        // Timed (manifest offsetSec) → each still sits at its real capture
        // moment; otherwise space the PNGs evenly across the duration.
        const bool timed = !shotFiles.isEmpty();
        const QStringList &vFiles = timed ? shotFiles : snaps;
        const int n = vFiles.size();
        auto shotDur = [&](int i) -> double {
            if (!timed)
                return durationSec_ > 0.0 ? durationSec_ / n : 2.0;
            // image i is the most-recent still for [its capture, the next
            // capture); the first one also fills the pre-roll before it.
            double dur;
            if (n == 1)         dur = durationSec_ > 0.0 ? durationSec_ : 2.0;
            else if (i == 0)    dur = shotOffs[1];
            else if (i < n - 1) dur = shotOffs[i + 1] - shotOffs[i];
            else                dur = (durationSec_ > shotOffs[i]
                                           ? durationSec_ : shotOffs[i] + 2.0)
                                      - shotOffs[i];
            return dur < 0.05 ? 0.05 : dur;
        };
        QString vContent;
        for (int i = 0; i < n; ++i)
            vContent += QStringLiteral("file '%1'\nduration %2\n")
                            .arg(fwd(QFileInfo(d.filePath(vFiles[i]))
                                         .absoluteFilePath()))
                            .arg(shotDur(i), 0, 'f', 3);
        // concat demuxer honours the last image's duration only if it's
        // repeated once more.
        vContent += QStringLiteral("file '%1'\n")
                        .arg(fwd(QFileInfo(d.filePath(vFiles.last()))
                                     .absoluteFilePath()));
        const QString vList = writeList(QStringLiteral(".mp4_vlist.txt"), vContent);
        if (vList.isEmpty()) {
            cleanupTemps();
            emit error(tr("Couldn't write the converter work file."));
            return false;
        }
        tempFiles_ << vList;

        outPath_ = d.filePath(QStringLiteral("session.mp4"));
        args << QStringLiteral("-f") << QStringLiteral("concat")
             << QStringLiteral("-safe") << QStringLiteral("0")
             << QStringLiteral("-i") << vList
             << QStringLiteral("-f") << QStringLiteral("concat")
             << QStringLiteral("-safe") << QStringLiteral("0")
             << QStringLiteral("-i") << aList
             << QStringLiteral("-map") << QStringLiteral("0:v")
             << QStringLiteral("-map") << QStringLiteral("1:a")
             // even dimensions + yuv420p so H.264 + every player is happy.
             << QStringLiteral("-vf")
             << QStringLiteral("scale=trunc(iw/2)*2:trunc(ih/2)*2,format=yuv420p")
             << QStringLiteral("-r") << QStringLiteral("30")
             << QStringLiteral("-c:v") << QStringLiteral("libx264")
             << QStringLiteral("-preset") << QStringLiteral("veryfast")
             << QStringLiteral("-crf") << QStringLiteral("23")
             << QStringLiteral("-af") << limiter
             << QStringLiteral("-c:a") << QStringLiteral("aac")
             << QStringLiteral("-b:a") << QStringLiteral("256k")
             << QStringLiteral("-shortest");
    } else {
        // Audio-only session → audio-only export (RECORDER_DESIGN.md §6).
        outPath_ = d.filePath(QStringLiteral("session.m4a"));
        args << QStringLiteral("-f") << QStringLiteral("concat")
             << QStringLiteral("-safe") << QStringLiteral("0")
             << QStringLiteral("-i") << aList
             << QStringLiteral("-af") << limiter
             << QStringLiteral("-c:a") << QStringLiteral("aac")
             << QStringLiteral("-b:a") << QStringLiteral("256k");
    }
    args << QStringLiteral("-progress") << QStringLiteral("pipe:1")
         << QStringLiteral("-nostats")
         << QStringLiteral("-loglevel") << QStringLiteral("error")
         << outPath_;

    convertingDir_ = sessionDir;
    progress_ = 0;
    errTail_.clear();
    canceled_ = false;

    proc_ = new QProcess(this);
    connect(proc_, &QProcess::readyReadStandardOutput,
            this, &SessionConverter::onProcStdout);
    connect(proc_, &QProcess::readyReadStandardError,
            this, &SessionConverter::onProcStderr);
    connect(proc_, &QProcess::started,
            this, &SessionConverter::applyBelowNormalPriority);
    connect(proc_, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this](int code, QProcess::ExitStatus st) {
                onProcFinished(code, int(st));
            });

    proc_->start(ff, args);
    setBusy(true);
    if (txLockout_) txLockout_(true);
    return true;
}

void SessionConverter::cancel() {
    if (!proc_ || proc_->state() == QProcess::NotRunning) return;
    canceled_ = true;
    proc_->kill();   // onProcFinished cleans up
}

// ── process I/O ──────────────────────────────────────────────────────────────
void SessionConverter::onProcStdout() {
    if (!proc_) return;
    const QByteArray chunk = proc_->readAllStandardOutput();
    const QList<QByteArray> lines = chunk.split('\n');
    for (const QByteArray &ln : lines) {
        if (ln.startsWith("out_time_us=")) {
            bool ok = false;
            const qint64 us = ln.mid(12).trimmed().toLongLong(&ok);
            if (ok && durationSec_ > 0.0) {
                int pct = int((double(us) / 1.0e6) / durationSec_ * 100.0);
                if (pct < 0) pct = 0;
                if (pct > 99) pct = 99;   // 100 only on progress=end
                setProgress(pct);
            }
        } else if (ln.startsWith("progress=end")) {
            setProgress(100);
        }
    }
}

void SessionConverter::onProcStderr() {
    if (!proc_) return;
    errTail_ += QString::fromLocal8Bit(proc_->readAllStandardError());
    if (errTail_.size() > 4000)                 // keep only the tail
        errTail_ = errTail_.right(4000);
}

void SessionConverter::onProcFinished(int exitCode, int exitStatus) {
    const bool ok = !canceled_ && exitStatus == int(QProcess::NormalExit) &&
                    exitCode == 0 && QFileInfo(outPath_).exists();
    const QString out = outPath_;
    const QString dir = convertingDir_;
    const bool wasCanceled = canceled_;
    const QString err = errTail_.trimmed();

    cleanupTemps();
    if (proc_) { proc_->deleteLater(); proc_ = nullptr; }
    if (txLockout_) txLockout_(false);
    setBusy(false);

    if (ok) {
        setProgress(100);
        emit finished(dir, out);
    } else if (wasCanceled) {
        QFile::remove(out);   // drop the partial file
        emit error(tr("Conversion canceled."));
    } else {
        QFile::remove(out);
        emit error(err.isEmpty()
                       ? tr("Conversion failed (exit %1).").arg(exitCode)
                       : tr("Conversion failed: %1").arg(err.right(300)));
    }
}

// ── helpers ──────────────────────────────────────────────────────────────────
void SessionConverter::setBusy(bool on) {
    if (busy_ == on) return;
    busy_ = on;
    emit busyChanged(on);
}

void SessionConverter::setProgress(int pct) {
    if (progress_ == pct) return;
    progress_ = pct;
    emit progressChanged(pct);
}

void SessionConverter::cleanupTemps() {
    for (const QString &f : tempFiles_) QFile::remove(f);
    tempFiles_.clear();
}

void SessionConverter::applyBelowNormalPriority() {
#ifdef Q_OS_WIN
    if (!proc_) return;
    const qint64 pid = proc_->processId();
    if (pid <= 0) return;
    HANDLE h = OpenProcess(PROCESS_SET_INFORMATION, FALSE, DWORD(pid));
    if (h) {
        SetPriorityClass(h, BELOW_NORMAL_PRIORITY_CLASS);
        CloseHandle(h);
    }
#endif
}

} // namespace lyra::recorder
