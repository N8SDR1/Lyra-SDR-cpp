// Lyra — KiwiSDR receiver link: messages and audio frames.
//
// Pure parsing and formatting, no network, so it can be tested alone.
// Written from the KiwiSDR project's published client (jks-prv/kiwiclient).
#pragma once

#include <QByteArray>
#include <QHash>
#include <QList>
#include <QPair>
#include <QString>

#include <vector>

namespace lyra::kiwi {

struct Tune {
    QString mod;            // the Kiwi's mode name
    int     lowHz  = 0;     // filter edges around `hz`, LSB negative
    int     highHz = 0;
    qint64  hz     = 0;     // zero-beat frequency, not the CW dial
    bool operator==(const Tune &) const = default;
};

// From Lyra's dial, mode and filter.  markerHz = dial minus receive centre
// (the CW pitch, 0 in other modes); the filter edges are around the centre.
Tune tuneFor(qint64 dialHz, const QString &mode, double lowHz, double highHz,
             int markerHz);
// offsetKHz: the Kiwi's own converter offset, taken off before sending.
QString tuneCommand(const Tune &t, double offsetKHz = 0.0);

// "MSG name=value name ..." -> pairs (values left encoded).
QList<QPair<QString, QString>> parseMessages(const QByteArray &frame);

struct Audio {
    bool   ok  = false;
    double dbm = -127.0;
    std::vector<float> samples;
};
Audio parseAudio(const QByteArray &frame);      // a "SND" frame

// The Kiwi's /status page: "key=value" lines.
QHash<QString, QString> parseStatus(const QByteArray &body);

// Plain words for a refusal message; empty when it is not one.
QString refusal(const QString &name, const QString &value);

}  // namespace lyra::kiwi
