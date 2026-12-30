#include "webreceivers.h"

#include <QSettings>
#include <QUrlQuery>

namespace lyra {

namespace {
// Lyra mode -> the names each site type understands.
QString siteMode(int kind, const QString &mode) {
    const QString m = mode.trimmed().toUpper();
    const bool kiwi = kind == WebReceiver::Kiwi;
    if (m == QLatin1String("LSB") || m == QLatin1String("DIGL"))
        return QStringLiteral("lsb");
    if (m.startsWith(QLatin1String("CW"))) return QStringLiteral("cw");
    if (m == QLatin1String("SAM"))
        return kiwi ? QStringLiteral("sam") : QStringLiteral("am");
    if (m == QLatin1String("AM") || m == QLatin1String("DSB"))
        return QStringLiteral("am");
    if (m == QLatin1String("FM") || m == QLatin1String("NFM"))
        return kiwi ? QStringLiteral("nbfm") : QStringLiteral("fm");
    return QStringLiteral("usb");
}

QUrl pageUrl(const QString &address) {
    QString a = address.trimmed();
    if (a.isEmpty()) return {};
    // "myreceiver.com:8073" would otherwise parse as a scheme.
    if (!a.contains(QLatin1String("://"))) a.prepend(QLatin1String("http://"));
    const QUrl u(a);
    const QString s = u.scheme().toLower();
    if (!u.isValid() || u.host().isEmpty()
        || (s != QLatin1String("http") && s != QLatin1String("https")))
        return {};
    return u;
}
}  // namespace

QVector<WebReceiver> WebReceivers::load() {
    QVector<WebReceiver> out;
    QSettings s;
    const int n = s.beginReadArray(QStringLiteral("webReceivers/list"));
    for (int i = 0; i < n && i < kMax; ++i) {
        s.setArrayIndex(i);
        WebReceiver r;
        r.name    = s.value(QStringLiteral("name")).toString();
        r.address = s.value(QStringLiteral("address")).toString();
        r.kind    = qBound(0, s.value(QStringLiteral("kind"), 0).toInt(), 2);
        out.append(r);
    }
    s.endArray();
    while (out.size() < kMax) out.append(WebReceiver{});
    return out;
}

void WebReceivers::save(const QVector<WebReceiver> &list) {
    QSettings s;
    s.remove(QStringLiteral("webReceivers/list"));
    s.beginWriteArray(QStringLiteral("webReceivers/list"), kMax);
    for (int i = 0; i < kMax; ++i) {
        s.setArrayIndex(i);
        const WebReceiver r = i < list.size() ? list[i] : WebReceiver{};
        s.setValue(QStringLiteral("name"), r.name);
        s.setValue(QStringLiteral("address"), r.address);
        s.setValue(QStringLiteral("kind"), r.kind);
    }
    s.endArray();
}

QString WebReceivers::displayName(const WebReceiver &r) {
    const QString n = r.name.trimmed();
    return n.isEmpty() ? pageUrl(r.address).host() : n;
}

int WebReceivers::guessKind(const QString &address) {
    const QUrl u = pageUrl(address);
    const QString h = u.host().toLower();
    if (h.contains(QLatin1String("kiwi")) || u.port() == 8073)
        return WebReceiver::Kiwi;
    if (h.contains(QLatin1String("websdr")) || u.port() == 8901)
        return WebReceiver::WebSdr;
    return -1;
}

QUrl WebReceivers::link(const WebReceiver &r, qint64 hz, const QString &mode,
                        bool *tuned) {
    if (tuned) *tuned = false;
    QUrl u = pageUrl(r.address);
    if (u.isEmpty() || r.kind == WebReceiver::PageOnly || hz <= 0) return u;
    const bool kiwi = r.kind == WebReceiver::Kiwi;
    if (kiwi && hz > 30000000) return u;

    // Keep what the operator put in the link (a Kiwi password, say); only
    // the tuning part is ours.
    const QString key = kiwi ? QStringLiteral("f") : QStringLiteral("tune");
    QUrlQuery q(u);
    q.removeAllQueryItems(key);
    QString v = QString::number(double(hz) / 1000.0, 'f', 2)
              + siteMode(r.kind, mode);
    if (kiwi) v += QLatin1String("z8");   // about 100 kHz across the waterfall
    q.addQueryItem(key, v);
    u.setQuery(q);
    u.setFragment(QString());
    if (u.path().isEmpty()) u.setPath(QStringLiteral("/"));
    if (tuned) *tuned = true;
    return u;
}

}  // namespace lyra
