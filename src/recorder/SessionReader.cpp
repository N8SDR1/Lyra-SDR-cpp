// Lyra-cpp — Session Recorder playback: session folder reader.

#include "recorder/SessionReader.h"

#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QtEndian>

#include <algorithm>
#include <cstring>

namespace lyra::recorder {

void SessionReader::clear() {
    closeFiles();
    dir_.clear();
    files_.clear();
    snaps_.clear();
    totalFrames_ = 0;
    rate_ = 48000;
}

void SessionReader::closeFiles() {
    if (cur_.isOpen()) cur_.close();
    curIndex_ = -1;
}

bool SessionReader::parseWav(const QString &path, AudioFile *out, int *rate) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return false;
    const QByteArray riff = f.read(12);
    if (riff.size() < 12 || !riff.startsWith("RIFF") || riff.mid(8, 4) != "WAVE")
        return false;

    int format = 0, bits = 0;
    out->path = path;
    out->channels = 0;
    while (true) {
        const QByteArray h = f.read(8);
        if (h.size() < 8) return false;
        const quint32 size = qFromLittleEndian<quint32>(h.constData() + 4);
        if (h.startsWith("fmt ")) {
            const QByteArray b = f.read(size);
            if (b.size() < 16) return false;
            format        = qFromLittleEndian<quint16>(b.constData());
            out->channels = qFromLittleEndian<quint16>(b.constData() + 2);
            *rate         = int(qFromLittleEndian<quint32>(b.constData() + 4));
            bits          = qFromLittleEndian<quint16>(b.constData() + 14);
        } else if (h.startsWith("data")) {
            if (!((format == 3 && bits == 32) || (format == 1 && bits == 16)))
                return false;
            if (out->channels < 1 || out->channels > 2 || *rate <= 0) return false;
            out->bytesPer = bits / 8;
            out->dataPos  = f.pos();
            // The size stays 0 when Lyra did not get to finish the file; then
            // the audio runs to the end of the file.
            const qint64 left = f.size() - f.pos();
            const qint64 bytes = (size == 0 || qint64(size) > left)
                                     ? left : qint64(size);
            out->frames = bytes / (qint64(out->channels) * out->bytesPer);
            return true;
        } else {
            if (!f.seek(f.pos() + size + (size & 1))) return false;
        }
    }
}

bool SessionReader::load(const QString &dir, QString *err) {
    clear();
    auto fail = [&](const QString &m) {
        clear();
        if (err) *err = m;
        return false;
    };
    const QDir d(dir);
    if (!d.exists())
        return fail(QStringLiteral("That recording's folder is gone."));

    const QStringList wavs =
        d.entryList({QStringLiteral("audio_*.wav")}, QDir::Files, QDir::Name);
    int rate = 0;
    for (const QString &name : wavs) {
        AudioFile a;
        int r = 0;
        if (!parseWav(d.filePath(name), &a, &r) || a.frames <= 0) continue;
        if (rate == 0) rate = r;
        if (r != rate) continue;
        a.first = totalFrames_;
        totalFrames_ += a.frames;
        files_.append(a);
    }
    if (files_.isEmpty())
        return fail(QStringLiteral("There is no audio in this recording."));
    rate_ = rate;
    dir_  = dir;

    // Snapshots, from the manifest when there is one.
    QFile mf(d.filePath(QStringLiteral("session.json")));
    bool manifest = false;
    if (mf.open(QIODevice::ReadOnly)) {
        const QJsonDocument doc = QJsonDocument::fromJson(mf.readAll());
        manifest = doc.isObject();
        const QJsonArray arr = doc.object().value(QStringLiteral("snapshots")).toArray();
        for (const QJsonValue &v : arr) {
            const QJsonObject o = v.toObject();
            // File name only: never follow a path out of the folder.
            const QString name =
                QFileInfo(o.value(QStringLiteral("file")).toString()).fileName();
            if (name.isEmpty() || !QFileInfo::exists(d.filePath(name))) continue;
            Snapshot s;
            s.path = d.filePath(name);
            // audioSec is the place in the audio.  Older sessions only have
            // the wall clock (offsetSec), which runs ahead of the audio when
            // the radio sent no receive audio during transmit.
            s.sec = o.contains(QStringLiteral("audioSec"))
                        ? o.value(QStringLiteral("audioSec")).toDouble()
                        : o.value(QStringLiteral("offsetSec")).toDouble();
            s.freqHz = qint64(o.value(QStringLiteral("freqHz")).toDouble());
            s.mode   = o.value(QStringLiteral("mode")).toString();
            snaps_.append(s);
        }
    }
    if (!manifest) {
        const QStringList pngs =
            d.entryList({QStringLiteral("snap_*.png")}, QDir::Files, QDir::Name);
        const QDateTime t0 = QFileInfo(files_.first().path).birthTime();
        for (int i = 0; i < pngs.size(); ++i) {
            Snapshot s;
            s.path = d.filePath(pngs[i]);
            s.sec = t0.isValid()
                        ? t0.msecsTo(QFileInfo(s.path).lastModified()) / 1000.0
                        : durationSec() * i / pngs.size();
            snaps_.append(s);
        }
    }
    for (Snapshot &s : snaps_) s.sec = std::clamp(s.sec, 0.0, durationSec());
    std::stable_sort(snaps_.begin(), snaps_.end(),
                     [](const Snapshot &a, const Snapshot &b) { return a.sec < b.sec; });
    return true;
}

int SessionReader::snapshotAt(double sec) const {
    if (snaps_.isEmpty()) return -1;
    int i = 0;
    while (i + 1 < snaps_.size() && snaps_[i + 1].sec <= sec) ++i;
    return i;
}

int SessionReader::read(qint64 startFrame, float *stereo, int frames) {
    int done = 0;
    while (done < frames) {
        const qint64 at = startFrame + done;
        if (at < 0 || at >= totalFrames_) break;
        int idx = 0;
        while (idx + 1 < files_.size() && files_[idx + 1].first <= at) ++idx;
        const AudioFile &a = files_[idx];
        if (idx != curIndex_) {
            closeFiles();
            cur_.setFileName(a.path);
            if (!cur_.open(QIODevice::ReadOnly)) break;
            curIndex_ = idx;
        }
        const qint64 inFile = at - a.first;
        const int want = int(std::min<qint64>(frames - done, a.frames - inFile));
        const int frameBytes = a.channels * a.bytesPer;
        const qint64 pos = a.dataPos + inFile * frameBytes;
        if (cur_.pos() != pos && !cur_.seek(pos)) break;
        raw_.resize(qsizetype(want) * frameBytes);
        const qint64 got = cur_.read(raw_.data(), raw_.size());
        const int n = got > 0 ? int(got / frameBytes) : 0;
        if (n == 0) break;
        const char *p = raw_.constData();
        for (int i = 0; i < n; ++i) {
            float v[2] = {0.0f, 0.0f};
            for (int c = 0; c < a.channels; ++c, p += a.bytesPer)
                v[c] = a.bytesPer == 4 ? qFromLittleEndian<float>(p)
                                       : qFromLittleEndian<qint16>(p) / 32768.0f;
            if (a.channels == 1) v[1] = v[0];
            stereo[2 * (done + i)]     = v[0];
            stereo[2 * (done + i) + 1] = v[1];
        }
        done += n;
    }
    return done;
}

} // namespace lyra::recorder
