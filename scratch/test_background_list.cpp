// A slow answer must not hold up the window, and closing while it is still
// on its way must be safe.
#include "midi/BackgroundList.h"
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QTimer>
#include <atomic>
#include <cstdio>
using lyra::midi::BackgroundList;
static int fails = 0;
#define CHECK(x) do { const bool ok_ = (x); if (!ok_) ++fails; std::printf("%s  %s\n", ok_ ? "ok  " : "FAIL", #x); } while (0)
static void spin(int ms) { QElapsedTimer t; t.start(); while (t.elapsed() < ms) { QCoreApplication::processEvents(); std::this_thread::sleep_for(std::chrono::milliseconds(1)); } }
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    std::atomic<int> asked{0};
    auto slow = [&asked]() { ++asked; std::this_thread::sleep_for(std::chrono::milliseconds(1500)); return QStringList{"CTR2-Max"}; };
    {
        QStringList got; qint64 took = 0; int answers = 0; bool here = false;
        const auto me = std::this_thread::get_id();
        BackgroundList b(slow, [&](const QStringList &l, qint64 ms) { got = l; took = ms; ++answers; here = std::this_thread::get_id() == me; });
        // The window's own heartbeat while the slow question runs.
        QElapsedTimer t; qint64 last = 0, worst = 0; t.start();
        QTimer beat; QObject::connect(&beat, &QTimer::timeout, [&] { worst = qMax(worst, t.elapsed() - last); last = t.elapsed(); });
        beat.start(10);
        b.ask(); const qint64 call = t.elapsed();
        b.ask(); b.ask();
        CHECK(call < 50); CHECK(b.busy());
        spin(1900);
        CHECK(got == QStringList{"CTR2-Max"}); CHECK(answers == 1); CHECK(asked == 1);
        CHECK(here); CHECK(took >= 1400); CHECK(worst < 200); CHECK(!b.busy());
        std::printf("      longest pause in the window: %lld ms\n", static_cast<long long>(worst));
        b.ask(); spin(1700); CHECK(answers == 2);
    }
    int late = 0;
    { BackgroundList b(slow, [&](const QStringList &, qint64) { ++late; }); b.ask(); spin(50); }   // destroyed while asking
    spin(1700); CHECK(late == 0);
    { BackgroundList b([] { return QStringList{}; }, [&](const QStringList &, qint64) { ++late; });
      b.ask(); std::this_thread::sleep_for(std::chrono::milliseconds(100)); }                    // answer waiting in the queue
    spin(100); CHECK(late == 0);
    { BackgroundList b(slow, [&](const QStringList &, qint64) { ++late; }); b.stop(); b.ask(); CHECK(!b.busy()); }
    std::printf("test_background_list: %s\n", fails ? "FAILED" : "ALL PASS");
    return fails ? 1 : 0;
}
