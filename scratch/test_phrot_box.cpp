// The "Learn my voice" screen: button, progress, result, use, stop.
#include "phrotlearnbox.h"

#include <QApplication>
#include <QElapsedTimer>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QThread>

#include <cmath>
#include <cstdio>

using namespace lyra::ui;
using namespace lyra::tx;
static int fails = 0;
static void expect(bool ok, const char *what) {
    std::printf("  %s: %s\n", ok ? "ok" : "FAIL", what);
    if (!ok) ++fails;
}
static void spin(int ms) {
    QElapsedTimer t; t.start();
    while (t.elapsed() < ms) { QCoreApplication::processEvents(QEventLoop::AllEvents, 20); QThread::msleep(2); }
}
// A buzzy voice in syllables.
static void talk(double seconds) {
    static double ph = 0; static long n = 0;
    double b[128] = {};
    for (int i = 0; i < int(seconds * 750); ++i) {
        for (int k = 0; k < 64; ++k, ++n) {
            ph += 120.0 / 48000; if (ph >= 1) ph -= 1;
            double v = 0;
            for (int h = 1; h < 20; ++h) v += std::cos(6.283185 * h * ph) / h;
            b[2 * k] = 0.15 * v * std::abs(std::sin(n * 0.00012));
        }
        phrotCapture().feed(b, 64);
    }
}

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    double now = 338, used = 0; QString why;
    PhrotLearnBox::Links l;
    l.nowHz = [&] { return now; };
    l.use = [&](double hz) { used = hz; now = hz; };
    l.whyNot = [&] { return why; };
    l.band = [] { return PhrotBand{100, 8000}; };
    PhrotLearnBox box(l);
    box.resize(330, 260); box.show();
    const auto buttons = box.findChildren<QPushButton *>();
    QPushButton *go = buttons[0], *use = buttons[1];
    auto *text = box.findChild<QLabel *>(); auto *bar = box.findChild<QProgressBar *>();
    spin(50);

    why = "no voice mode"; go->click();
    expect(text->text() == why && !phrotCapture().running(), "says why it can't start");
    why.clear(); now = 1000; go->click(); spin(300);
    expect(go->text() == "Stop" && bar->isVisible(), "listening");
    go->click();
    expect(!phrotCapture().running() && used == 0, "stop changes nothing");
    go->click(); spin(2800);
    expect(!phrotCapture().running() && text->text().contains("Press Start"), "no audio: says so and stops");
    go->click(); talk(20); spin(300);
    expect(bar->value() > 5, "the bar moves");
    for (int i = 0; i < 10 && !phrotCapture().full(); ++i) talk(10);
    expect(phrotCapture().full(), "enough speech");
    QElapsedTimer t; t.start();
    while (!use->isVisible() && t.elapsed() < 20000 && !text->text().contains("already right")) spin(50);
    std::printf("    %s\n", qPrintable(text->text()));
    expect(use->isVisible(), "offers the result");
    if (argc > 1) box.grab().save(QString::fromLocal8Bit(argv[1]));
    expect(used == 0, "nothing is used until asked");
    use->click();
    expect(used >= 100 && used <= 2000 && !use->isVisible(), "then it is");
    go->click(); talk(5); spin(250);
    why = "TCI now"; spin(300);
    expect(!phrotCapture().running() && text->text() == why, "stops if the audio source changes");
    why.clear(); go->click(); talk(5);      // closed while listening
    std::printf(fails ? "%d FAILED\n" : "ALL PASS\n", fails);
    return fails ? 1 : 0;
}
