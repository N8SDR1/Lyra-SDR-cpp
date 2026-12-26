// Lyra-cpp — Session Recorder playback: reads one recorded session folder.
//
// Joins audio_001.wav, audio_002.wav ... into one continuous timeline and
// lists the panadapter snapshots with the audio time each belongs to.  Also
// copes with a session whose recording was cut short (no session.json, WAV
// header sizes never filled in).
//
// Qt Core only, no audio device: the player window owns the sound output.

#pragma once

#include <QFile>
#include <QList>
#include <QString>

namespace lyra::recorder {

class SessionReader {
public:
    struct Snapshot {
        QString path;
        double  sec    = 0.0;   // place on the audio timeline
        qint64  freqHz = 0;
        QString mode;
    };

    // Reads the headers and the manifest.  No file stays open afterwards.
    bool load(const QString &dir, QString *err = nullptr);
    void clear();

    QString dir()         const { return dir_; }
    int     sampleRate()  const { return rate_; }
    qint64  totalFrames() const { return totalFrames_; }
    double  durationSec() const {
        return rate_ > 0 ? double(totalFrames_) / rate_ : 0.0;
    }
    const QList<Snapshot> &snapshots() const { return snaps_; }
    // The snapshot showing at `sec` (the first one also covers the time
    // before it).  -1 when the session has none.
    int     snapshotAt(double sec) const;

    // Reads up to `frames` stereo frames from `startFrame`; mono files are
    // copied to both sides.  Returns the number of frames read, 0 at the end.
    int     read(qint64 startFrame, float *stereo, int frames);
    // Closes the WAV so the folder can be renamed or deleted.
    void    closeFiles();

private:
    struct AudioFile {
        QString path;
        int     channels  = 1;
        int     bytesPer  = 4;       // 4 = float, 2 = 16-bit
        qint64  dataPos   = 44;
        qint64  frames    = 0;
        qint64  first     = 0;       // timeline frame this file starts at
    };
    static bool parseWav(const QString &path, AudioFile *out, int *rate);

    QString          dir_;
    int              rate_ = 48000;
    qint64           totalFrames_ = 0;
    QList<AudioFile> files_;
    QList<Snapshot>  snaps_;
    QFile            cur_;
    int              curIndex_ = -1;
    QByteArray       raw_;
};

} // namespace lyra::recorder
