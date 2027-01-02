// Web receivers (KiwiSDR / WebSDR) the operator saved: the link that opens
// one in the browser on Lyra's frequency and mode.  Per-PC list, like Apps.
#pragma once

#include <QString>
#include <QUrl>
#include <QVector>

namespace lyra {

struct WebReceiver {
    enum Kind { Kiwi = 0, WebSdr = 1, PageOnly = 2 };
    QString name;
    QString address;
    int     kind = Kiwi;
};

class WebReceivers {
public:
    static constexpr int kMax = 8;

    static QVector<WebReceiver> load();
    static void save(const QVector<WebReceiver> &list);

    static QString displayName(const WebReceiver &r);

    // Best guess from an address the operator typed or pasted.
    static int guessKind(const QString &address);

    // Empty when the address is not a web address.  `tuned` says whether the
    // frequency went into the link: not for PageOnly, nor above 30 MHz on a
    // Kiwi.  hz is the dial (the carrier in CW, as Lyra shows it).
    static QUrl link(const WebReceiver &r, qint64 hz, const QString &mode,
                     bool *tuned = nullptr);
};

}  // namespace lyra
