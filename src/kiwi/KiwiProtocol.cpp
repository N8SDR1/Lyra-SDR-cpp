#include "KiwiProtocol.h"

#include <QObject>
#include <QtEndian>

#include <algorithm>
#include <cmath>

namespace lyra::kiwi {

namespace {
constexpr int kMaxEdgeHz = 5980;      // 12 kHz audio from the Kiwi
constexpr quint8 kFlagStereo       = 0x08;
constexpr quint8 kFlagCompressed   = 0x10;
constexpr quint8 kFlagLittleEndian = 0x80;
}  // namespace

Tune tuneFor(qint64 dialHz, const QString &mode, double lowHz, double highHz,
             int markerHz) {
    const QString m = mode.trimmed().toUpper();
    Tune t;
    t.hz     = dialHz - markerHz;
    t.lowHz  = int(std::lround(std::min(lowHz, highHz)));
    t.highHz = int(std::lround(std::max(lowHz, highHz)));
    if (m == QLatin1String("FM") || m == QLatin1String("NFM")) {
        t.mod = QStringLiteral("nbfm");
        t.lowHz = -kMaxEdgeHz;
        t.highHz = kMaxEdgeHz;
        return t;
    }
    if (m == QLatin1String("SAM"))      t.mod = QStringLiteral("sam");
    else if (m == QLatin1String("AM") || m == QLatin1String("DSB"))
        t.mod = QStringLiteral("am");
    else if (m == QLatin1String("CWU") || m == QLatin1String("CW"))
        t.mod = QStringLiteral("cw");
    else if (m == QLatin1String("LSB") || m == QLatin1String("DIGL")
             || m == QLatin1String("CWL"))
        t.mod = QStringLiteral("lsb");  // CWL is a narrow lower sideband
    else
        t.mod = QStringLiteral("usb");
    t.lowHz  = std::clamp(t.lowHz, -kMaxEdgeHz, kMaxEdgeHz - 50);
    t.highHz = std::clamp(t.highHz, t.lowHz + 50, kMaxEdgeHz);
    return t;
}

QString tuneCommand(const Tune &t, double offsetKHz) {
    return QStringLiteral("SET mod=%1 low_cut=%2 high_cut=%3 freq=%4")
        .arg(t.mod).arg(t.lowHz).arg(t.highHz)
        .arg(double(t.hz) / 1000.0 - offsetKHz, 0, 'f', 3);
}

QList<QPair<QString, QString>> parseMessages(const QByteArray &frame) {
    QList<QPair<QString, QString>> out;
    if (!frame.startsWith("MSG")) return out;
    for (const QByteArray &p : frame.mid(4).split(' ')) {
        if (p.isEmpty()) continue;
        const int eq = p.indexOf('=');
        out.append({QString::fromUtf8(eq < 0 ? p : p.left(eq)),
                    eq < 0 ? QString() : QString::fromUtf8(p.mid(eq + 1))});
    }
    return out;
}

Audio parseAudio(const QByteArray &frame) {
    Audio a;
    constexpr int kHead = 10;          // "SND" flags seq(4) smeter(2)
    if (!frame.startsWith("SND") || frame.size() < kHead) return a;
    const auto *u = reinterpret_cast<const uchar *>(frame.constData());
    const quint8 flags = u[3];
    a.dbm = 0.1 * qFromBigEndian<quint16>(u + 8) - 127.0;
    // Lyra asks for plain mono; the first blocks can still be compressed.
    if (flags & (kFlagCompressed | kFlagStereo)) return a;
    const int n = int(frame.size() - kHead) / 2;
    a.samples.resize(size_t(n));
    for (int i = 0; i < n; ++i) {
        const uchar *p = u + kHead + 2 * i;
        const qint16 s = (flags & kFlagLittleEndian)
            ? qFromLittleEndian<qint16>(p) : qFromBigEndian<qint16>(p);
        a.samples[size_t(i)] = float(s) / 32768.0f;
    }
    a.ok = true;
    return a;
}

QHash<QString, QString> parseStatus(const QByteArray &body) {
    QHash<QString, QString> out;
    for (const QByteArray &line : body.left(16384).split('\n')) {
        const int eq = line.indexOf('=');
        if (eq > 0)
            out.insert(QString::fromUtf8(line.left(eq)).trimmed(),
                       QString::fromUtf8(line.mid(eq + 1)).trimmed());
    }
    return out;
}

QString refusal(const QString &name, const QString &value) {
    if (name == QLatin1String("too_busy"))
        return QObject::tr("All of its listening slots are taken.");
    if (name == QLatin1String("down"))
        return QObject::tr("The receiver is switched off or being updated.");
    if (name == QLatin1String("inactivity_timeout"))
        return QObject::tr("The owner's idle time limit was reached.");
    if (name == QLatin1String("ip_limit"))
        return QObject::tr("You reached the owner's daily listening limit.");
    if (name == QLatin1String("redirect"))
        return QObject::tr("It wants to send you to another receiver. Open "
                           "it in the browser.");
    if (name == QLatin1String("kiwi_kick"))
        return QObject::tr("The owner ended the connection.");
    if (name == QLatin1String("badp") && value != QLatin1String("0")) {
        if (value == QLatin1String("5"))
            return QObject::tr("It allows only one connection from your "
                               "address. Close it in your browser first.");
        if (value == QLatin1String("2") || value == QLatin1String("6"))
            return QObject::tr("It is not ready. Try again in a minute.");
        return QObject::tr("It needs a password, or only password slots are "
                           "left.");
    }
    return {};
}

}  // namespace lyra::kiwi
