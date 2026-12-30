// Links for saved web receivers.
#include "webreceivers.h"
#include <cstdio>
using lyra::WebReceiver; using lyra::WebReceivers;
static int fails = 0;
static void eq(const char *what, const QString &got, const QString &want) {
    if (got == want) return;
    ++fails;
    std::printf("FAIL %s: got '%s' want '%s'\n", what, qPrintable(got), qPrintable(want));
}
static QString L(const char *a, int k, qint64 hz, const char *m, bool *t = nullptr) {
    return WebReceivers::link({QString(), QString::fromLatin1(a), k}, hz,
                              QString::fromLatin1(m), t).toString(QUrl::FullyEncoded);
}
int main() {
    const int K = WebReceiver::Kiwi, W = WebReceiver::WebSdr, P = WebReceiver::PageOnly;
    bool t = false;
    eq("kiwi", L("http://my.kiwi:8073", K, 3630000, "LSB", &t), "http://my.kiwi:8073/?f=3630.00lsbz8");
    if (!t) { ++fails; std::puts("FAIL tuned flag"); }
    eq("no scheme", L(" my.kiwi:8073/ ", K, 7021300, "CWL"), "http://my.kiwi:8073/?f=7021.30cwz8");
    eq("keeps password", L("http://k:8073/?f=1am&pwd=x", K, 14200010, "DIGU"), "http://k:8073/?pwd=x&f=14200.01usbz8");
    eq("sam", L("k:8073", K, 5000000, "SAM"), "http://k:8073/?f=5000.00samz8");
    eq("fm", L("k:8073", K, 29600000, "FM"), "http://k:8073/?f=29600.00nbfmz8");
    eq("above 30", L("k:8073", K, 50125000, "USB", &t), "http://k:8073");
    if (t) { ++fails; std::puts("FAIL tuned above 30 MHz"); }
    eq("websdr", L("http://websdr.example.nl:8901/", W, 7150000, "LSB"), "http://websdr.example.nl:8901/?tune=7150.00lsb");
    eq("websdr sam", L("https://w.org/a/", W, 7293000, "SAM"), "https://w.org/a/?tune=7293.00am");
    eq("websdr 6m", L("w.org", W, 50125000, "USB"), "http://w.org/?tune=50125.00usb");
    eq("page", L("https://w.org/x?y=1", P, 7150000, "LSB"), "https://w.org/x?y=1");
    eq("empty", L("", K, 7150000, "LSB"), "");
    eq("file refused", L("file:///c:/windows/x.exe", K, 7150000, "LSB"), "");
    eq("script refused", L("javascript://x/1", P, 7150000, "LSB"), "");
    if (WebReceivers::guessKind("21000.proxy.kiwisdr.com:8073") != K
        || WebReceivers::guessKind("http://websdr.org/") != W
        || WebReceivers::guessKind("http://w7xyz.net/") != -1) { ++fails; std::puts("FAIL guess"); }
    eq("name", WebReceivers::displayName({"", "http://a.b:8073", K}), "a.b");
    std::printf("%s\n", fails ? "FAILED" : "web receivers: all passed");
    return fails ? 1 : 0;
}
