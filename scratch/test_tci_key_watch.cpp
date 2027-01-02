// TciKeyWatch: a TCI program that keyed the radio and froze lets go.
// First the rules, then real sockets: a healthy program and a frozen one.
#include "tci/TciKeyWatch.h"
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QSemaphore>
#include <QThread>
#include <QTimer>
#include <QUrl>
#include <QWebSocket>
#include <QWebSocketServer>
#include <cstdio>
using W = lyra::tci::TciKeyWatch;
static int bad = 0;
#define CHECK(c, m) do { if (!(c)) { std::printf("FAIL: %s\n", m); ++bad; } \
                         else std::printf("ok  : %s\n", m); } while (0)

// Seconds until tick() says "frozen", or -1.  Ticks once a second from t0.
static int secondsToDrop(W &w, const void *c, int limit, long long t0, int maxS) {
    for (int s = 0; s <= maxS; ++s)
        if (w.tick(c, limit, t0 + 1000LL * s)) return s;
    return -1;
}

// Runs a client in its own thread; freeze() blocks that thread for good.
struct Client {
    QThread t; QWebSocket *ws = nullptr; QSemaphore hold;
    void start(const QUrl &u) {
        t.start(); auto *ctx = new QObject; ctx->moveToThread(&t);
        QMetaObject::invokeMethod(ctx, [this, u] { ws = new QWebSocket; ws->open(u); });
    }
    void freeze() { QMetaObject::invokeMethod(ws, [this] { hold.acquire(); }); }
    void end() { hold.release(); t.quit(); t.wait(3000); }
};

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    int a = 0, b = 0;
    { W w; w.answered(&a, 0);
      CHECK(secondsToDrop(w, &a, 15, 1000, 60) == 15, "answers, then silent: dropped after 15 s"); }
    { W w; w.answered(&a, 0);
      CHECK(secondsToDrop(w, &a, 30, 1000, 60) == 30, "set to 30 s: dropped after 30 s"); }
    { W w; w.heard(&a, 0);
      CHECK(secondsToDrop(w, &a, 15, 1000, 600) == -1, "never answered a ping: left alone"); }
    { W w; w.answered(&a, 0); bool drop = false;
      for (int s = 0; s < 600; ++s) { drop |= w.tick(&a, 15, 1000LL * s);
          if (s % 10 == 9) w.answered(&a, 1000LL * s); }
      CHECK(!drop, "10 minute over, program answers: not cut"); }
    { W w; w.answered(&a, 0); bool drop = false;
      for (int s = 0; s < 100; ++s) { w.heard(&a, 1000LL * s); drop |= w.tick(&a, 15, 1000LL * s); }
      CHECK(!drop, "sends audio but no answers: not cut"); }
    { W w; w.answered(&a, 0); for (int s = 0; s < 10; ++s) w.tick(&a, 15, 1000LL * s);
      CHECK(!w.tick(&a, 15, 40000), "Lyra itself held up for 30 s: program not blamed"); }
    { W w; w.answered(&a, 0); bool drop = false;
      for (int s = 0; s < 300; ++s) drop |= w.tick(nullptr, 15, 1000LL * s);
      CHECK(!drop && !w.tick(&a, 15, 300000), "quiet while receiving, then keys: full time again"); }
    { W w; w.answered(&a, 0); w.answered(&b, 0); w.forget(&a);
      CHECK(secondsToDrop(w, &a, 15, 1000, 60) == -1, "a closed program is forgotten"); }

    // Real sockets, with the seconds made short (limit 2 s).
    QWebSocketServer srv("t", QWebSocketServer::NonSecureMode);
    CHECK(srv.listen(QHostAddress::LocalHost), "server up");
    Client good, frozen; W w; QElapsedTimer clk; clk.start();
    QList<QWebSocket *> in; QWebSocket *gone = nullptr; int pongs = 0;
    QObject::connect(&srv, &QWebSocketServer::newConnection, [&] {
        auto *ws = srv.nextPendingConnection(); in << ws;
        QObject::connect(ws, &QWebSocket::pong, [&, ws] { ++pongs; w.answered(ws, clk.elapsed()); });
        QObject::connect(ws, &QWebSocket::disconnected, [&, ws] { gone = ws; });
        ws->ping();
    });
    auto wait = [&](int ms) { QEventLoop l; QTimer::singleShot(ms, &l, &QEventLoop::quit); l.exec(); };
    auto run = [&](QWebSocket *who, int ticks) {
        for (int i = 0; i < ticks; ++i) {
            if (w.tick(who, 2, clk.elapsed())) { who->abort(); return true; }
            who->ping(); wait(500);
        }
        return false;
    };
    good.start(srv.serverUrl()); wait(600);
    frozen.start(srv.serverUrl()); wait(600);
    CHECK(in.size() == 2 && pongs == 2, "both programs answer the first ping");
    CHECK(!run(in[0], 10), "healthy program holding TX for 5 s: not cut");
    frozen.freeze();
    CHECK(run(in[1], 12), "frozen program holding TX: caught");
    wait(50);
    CHECK(gone == in[1], "its connection closes, which is what drops TX");
    CHECK(in[0]->state() == QAbstractSocket::ConnectedState, "the other program stays connected");
    good.end(); frozen.end();
    std::printf(bad ? "%d FAILED\n" : "ALL PASS\n", bad);
    return bad ? 1 : 0;
}
