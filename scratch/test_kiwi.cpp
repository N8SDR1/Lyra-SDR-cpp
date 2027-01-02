// KiwiSDR link: messages, audio frames, buffer, and a session against a
// stand-in receiver on this computer.  "live <address>" = one short real try.
#include "kiwi/KiwiReceiver.h"
#include <QCoreApplication>
#include <QUrl>
#include <QWebSocket>
#include <QWebSocketServer>
#include <QTimer>
#include <cmath>
#include <cstdio>
using namespace lyra::kiwi;
static int fails = 0;
#define CHECK(c) do { if (!(c)) { ++fails; std::printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)
static void spin(int ms) { QEventLoop l; QTimer::singleShot(ms, &l, &QEventLoop::quit); l.exec(); }

static QByteArray snd(int n, quint8 flags = 0, int sm = 540, qint16 v = 1000) {
    QByteArray f("SND"); f.append(char(flags)); f.append(4, '\0');
    f.append(char(sm >> 8)); f.append(char(sm & 255));
    for (int i = 0; i < n; ++i) { f.append(char(v >> 8)); f.append(char(v & 255)); }
    return f;
}
static void pure() {
    CHECK(tuneCommand(tuneFor(3630000, "LSB", -3000, -200, 0)) == "SET mod=lsb low_cut=-3000 high_cut=-200 freq=3630.000");
    // CW: the Kiwi gets the zero-beat frequency; the filter sits on the pitch.
    CHECK(tuneCommand(tuneFor(7030000, "CWU", 475, 725, 600)) == "SET mod=cw low_cut=475 high_cut=725 freq=7029.400");
    CHECK(tuneCommand(tuneFor(7030000, "CWL", -725, -475, -600)) == "SET mod=lsb low_cut=-725 high_cut=-475 freq=7030.600");
    CHECK(tuneFor(7e6, "USB", 100, 10000, 0).highHz == 5980);
    CHECK(tuneFor(7e6, "FM", -100, 100, 0).mod == "nbfm");
    CHECK(tuneFor(7e6, "SAM", -4000, 4000, 0).mod == "sam");
    CHECK(tuneCommand(tuneFor(144200000, "USB", 200, 3000, 0), 116000).endsWith("freq=28200.000"));
    const auto m = parseMessages("MSG a=1 b c=x=y");
    CHECK(m.size() == 3 && m[0].second == "1" && m[1].second.isEmpty() && m[2].second == "x=y");
    const Audio a = parseAudio(snd(512));
    CHECK(a.ok && a.samples.size() == 512 && std::abs(a.dbm + 73.0) < 0.01 && std::abs(a.samples[0] - 1000 / 32768.f) < 1e-6);
    CHECK(!parseAudio(snd(4, 0x10)).ok); CHECK(!parseAudio("SND").ok); CHECK(!parseAudio("").ok);
    CHECK(!refusal("too_busy", "4").isEmpty()); CHECK(refusal("badp", "0").isEmpty()); CHECK(!refusal("badp", "1").isEmpty());
    CHECK(parseStatus("name=A=b\nusers_max=4\r\n").value("users_max") == "4");
}
// A tone at a slightly wrong rate must come out clean, at the right pitch,
// with the buffer staying near its target.
static void audio() {
    for (double rate : {11994.0, 12001.1, 12006.0, 20250.0}) {
        KiwiAudio k; k.setInputRate(12000.0 < rate && rate > 20000 ? rate : 12001.1);
        const double nominal = rate > 20000 ? rate : 12001.1;
        std::vector<float> in(512); std::vector<std::int16_t> out(2 * 480);
        double t = 0, credit = 0, s = 0, c = 0, e = 0; long n = 0; int zeros = 0;
        for (int b = 0; b < 100 * 60; ++b) {              // one minute
            credit += rate / 100.0;
            while (credit >= 512) { for (auto &v : in) { v = 0.5f * float(std::sin(2 * 3.14159265358979 * 1000.0 * t / nominal)); ++t; } k.push(in.data(), 512); credit -= 512; }
            k.pull(out.data(), 480);
            if (b < 100 * 50) continue;
            for (int i = 0; i < 480; ++i, ++n) { const double y = out[2 * i] / 32767.0; e += y * y; }
            for (int i = 0; i < 480; ++i) zeros += out[2 * i] == 0 && out[2 * i + 1] == 0;
        }
        (void)s; (void)c;
        const double rms = std::sqrt(e / n), buf = k.bufferedSec();
        std::printf("rate %.1f: rms %.4f buffered %.2f s\n", rate, rms, buf);
        CHECK(std::abs(rms - 0.3536) < 0.004); CHECK(buf > 0.2 && buf < 0.5); CHECK(zeros < n / 10);
    }
    KiwiAudio k; std::vector<std::int16_t> o(960); k.pull(o.data(), 480); CHECK(o[0] == 0 && k.level() == 0.0);
    std::vector<float> big(12000 * 3, 0.1f); k.push(big.data(), int(big.size())); CHECK(k.bufferedSec() < 0.4);
}
static void session() {
    QWebSocketServer srv("kiwi", QWebSocketServer::NonSecureMode); CHECK(srv.listen(QHostAddress::LocalHost));
    QStringList got; QWebSocket *peer = nullptr; QTimer feed; bool refuse = false;
    QObject::connect(&srv, &QWebSocketServer::newConnection, [&] {
        peer = srv.nextPendingConnection();
        QObject::connect(peer, &QWebSocket::textMessageReceived, [&](const QString &t) {
            got << t;
            if (t.startsWith("SET auth")) {
                if (refuse) { peer->sendBinaryMessage("MSG too_busy=4"); return; }
                peer->sendBinaryMessage("MSG bandwidth=30000000 audio_rate=12000 sample_rate=12001.1"); feed.start(43);
            }
        });
    });
    QObject::connect(&feed, &QTimer::timeout, [&] { if (peer) peer->sendBinaryMessage(snd(512, 0, 540, 0)); });
    const QUrl page(QStringLiteral("http://127.0.0.1:%1/?pwd=abc").arg(srv.serverPort()));
    KiwiReceiver rx; QString why; int ranges = 0;
    QObject::connect(&rx, &KiwiReceiver::failed, [&](const QString &w) { why = w; });
    QObject::connect(&rx, &KiwiReceiver::rangeChanged, [&] { ++ranges; });
    rx.setVolume(0); rx.setTune(tuneFor(3630000, "LSB", -3000, -200, 0)); rx.openSocket(page); spin(700);
    CHECK(rx.state() == KiwiReceiver::State::Listening); CHECK(why.isEmpty());
    CHECK(got.value(0) == "SET auth t=kiwi p=# ipl=abc"); CHECK(got.contains("SET ident_user=Lyra%20SDR"));
    CHECK(got.contains("SET mod=lsb low_cut=-3000 high_cut=-200 freq=3630.000")); CHECK(got.contains("SET compression=0"));
    CHECK(std::abs(rx.dbm() + 73) < 0.1);
    const bool sound = rx.audible(); std::printf("sound device: %s\n", sound ? "yes" : "none");
    // A fast spin of the dial: far fewer commands, and the last one arrives.
    got.clear(); for (int i = 1; i <= 100; ++i) { rx.setTune(tuneFor(3630000 + 10 * i, "LSB", -3000, -200, 0)); spin(3); } spin(200);
    const int sent = int(got.filter("SET mod=").size()); std::printf("100 dial steps -> %d commands\n", sent);
    CHECK(sent >= 2 && sent <= 30); CHECK(got.filter("SET mod=").value(sent - 1).endsWith("freq=3631.000"));
    if (sound) {                                          // mute on transmit
        rx.setTransmitting(true);  CHECK(!rx.audible());
        rx.setTransmitting(false); CHECK(!rx.audible()); spin(1000); CHECK(rx.audible());
        rx.setMuteOnTx(false); rx.setTransmitting(true); CHECK(rx.audible()); rx.setTransmitting(false); rx.setMuteOnTx(true);
        spin(900); rx.setWanted(false); CHECK(!rx.audible()); rx.setWanted(true); CHECK(rx.audible());
    }
    rx.setTune(tuneFor(50125000, "USB", 200, 3000, 0)); spin(150); CHECK(!rx.inRange() && !rx.audible());
    rx.setTune(tuneFor(7150000, "LSB", -3000, -200, 0)); spin(150); CHECK(rx.inRange() && ranges == 2 && rx.audible() == sound);
    feed.stop(); peer->close(); spin(200); CHECK(rx.state() == KiwiReceiver::State::Off && !why.isEmpty() && !rx.audible());
    refuse = true; why.clear(); rx.openSocket(page); spin(300);
    CHECK(rx.state() == KiwiReceiver::State::Off && why.contains("slots"));
}
int main(int c, char **v) {
    QCoreApplication app(c, v);
    if (c > 2 && QString(v[1]) == "live") {
        KiwiReceiver rx; rx.setVolume(0);
        QObject::connect(&rx, &KiwiReceiver::failed, [](const QString &w) { std::printf("refused: %s\n", qPrintable(w)); });
        rx.setTune(tuneFor(5000000, "AM", -3000, 3000, 0)); rx.connectTo(QUrl(v[2]));
        for (int i = 0; i < 12; ++i) { spin(1000); if (i == 6) rx.setTune(tuneFor(10000000, "AM", -3000, 3000, 0));
            std::printf("%2d s state %d  %.0f dBm  sound %d  '%s'\n", i + 1, int(rx.state()), rx.dbm(), rx.audible(), qPrintable(rx.stationName())); }
        return 0;
    }
    pure(); audio(); session();
    std::printf("%s\n", fails ? "FAILED" : "kiwi: all passed");
    return fails ? 1 : 0;
}
