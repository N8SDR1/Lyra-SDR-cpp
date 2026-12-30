// Recording player test: real RecorderEngine session -> SessionReader ->
// PlayerDialog on the default sound device, silent (volume 0).
// Build + run:  cmake --build build --target test_player
#include <QCheckBox>
#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QElapsedTimer>
#include <QImage>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QLabel>
#include <QPushButton>
#include <QSettings>
#include <QSlider>
#include <QTemporaryDir>
#include <QThread>
#include <cmath>
#include <cstdio>
#include <vector>
#include "playerdialog.h"
#include "recorder/RecorderEngine.h"
#include "recorder/SessionReader.h"
using namespace lyra::recorder;
static int g_fail = 0;
#define CHECK(c) do { bool ok_=(c); std::printf("%s  %s\n", ok_?"ok  ":"FAIL", #c); if(!ok_) ++g_fail; } while(0)
static void spin(int ms){ QElapsedTimer t; t.start(); while(t.elapsed()<ms){ QCoreApplication::processEvents(); QThread::msleep(2);} }

int main(int argc, char **argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    QApplication app(argc, argv);
    QTemporaryDir tmp;
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, tmp.path());
    app.setOrganizationName("LyraTest"); app.setApplicationName("player_test");
    QSettings().setValue("recorder/playVolume", 0);
    const QString root = tmp.path() + "/rec";

    // 12 s ramp, split at 1 MB (5.46 s), three pictures at known places.
    QString dir;
    const int N = 576000;
    auto val = [](int i){ return float(i % 1000) / 2000.0f; };
    {
        RecorderEngine e; RecorderConfig c = e.config();
        c.path = root; c.snapshotsOn = false; c.splitMB = 1; c.hardLimitMin = 0; c.capMB = 0;
        e.setConfig(c);
        e.start(3630000, "LSB"); dir = e.sessionDir();
        std::vector<float> b(4800);
        const Qt::GlobalColor col[3] = {Qt::red, Qt::green, Qt::blue};
        for (int i = 0; i < N; i += 4800) {
            if (i % 192000 == 0) {           // 0, 4, 8 s
                const QString p = e.reserveSnapshotFile();
                QImage im(1600, 600, QImage::Format_RGB32); im.fill(col[i/192000]); im.save(p);
                e.noteSnapshot(p, 3630000, "LSB");
            }
            for (int k = 0; k < 4800; ++k) b[k] = val(i + k);
            e.feedAudio(b.data(), 4800, 1); QThread::usleep(600);
        }
        e.stop();
    }
    SessionReader r; QString err;
    CHECK(r.load(dir, &err));
    CHECK(QDir(dir).entryList({"audio_*.wav"}).size() == 3);
    CHECK(r.totalFrames() == N);
    CHECK(r.snapshots().size() == 3);
    CHECK(r.snapshotAt(3.9) == 0 && r.snapshotAt(4.0) == 1 && r.snapshotAt(11.0) == 2);
    {   // odd-sized reads across the file joins, every sample exact
        std::vector<float> b(2 * 7777); qint64 at = 0; bool same = true; int n;
        while ((n = r.read(at, b.data(), 7777)) > 0) {
            for (int i = 0; i < n; ++i) same &= b[2*i] == val(int(at + i)) && b[2*i+1] == b[2*i];
            at += n;
        }
        CHECK(at == N); CHECK(same);
        CHECK(r.read(N, b.data(), 10) == 0);
        r.closeFiles();
    }
    // Cut-short session: no manifest, WAV size never filled in.
    {
        const QString d2 = root + "/2020-01-01_cut"; QDir().mkpath(d2);
        QFile::copy(dir + "/audio_003.wav", d2 + "/audio_001.wav");
        QFile::copy(dir + "/snap_0001.png", d2 + "/snap_0001.png");
        QFile f(d2 + "/audio_001.wav"); (void)f.open(QIODevice::ReadWrite); f.seek(40); f.write(QByteArray(4, 0)); f.close();
        SessionReader q; CHECK(q.load(d2)); CHECK(q.totalFrames() > 0 && q.totalFrames() == (QFileInfo(d2 + "/audio_001.wav").size() - 44) / 4);
        CHECK(q.snapshots().size() == 1);
        QDir().mkpath(root + "/2019_empty");
        CHECK(!q.load(root + "/2019_empty", &err) && !err.isEmpty());
        CHECK(!q.load(root + "/nope", &err));
    }

    lyra::ui::PlayerDialog p;
    bool tx = false;
    p.setRootProvider([&]{ return root; });
    p.setRecordingProvider([]{ return QString(); });
    p.setTxActiveProbe([&]{ return tx; });
    p.openSession(QString()); p.show(); spin(400);
    auto *list = p.findChild<QComboBox *>();
    CHECK(list->count() == 2);
    CHECK(QFileInfo(list->currentData().toString()) == QFileInfo(dir));
    auto color = [&]{ for (auto *l : p.findChildren<QLabel *>()) if (!l->pixmap().isNull()) { QImage i=l->pixmap().toImage(); return i.pixelColor(i.width()/2,i.height()/2);} return QColor(); };
    CHECK(color() == QColor(Qt::red));
    tx = true;  p.play(); CHECK(!p.playing());
    tx = false; p.play(); CHECK(p.playing());
    QElapsedTimer t; t.start(); double prev = -1; bool mono = true;
    for (int i = 0; i < 6; ++i) { spin(500); const double s = p.positionSec(); mono &= s >= prev; prev = s;
        std::printf("      wall %.2f  position %.2f\n", t.elapsed()/1000.0, s); }
    CHECK(mono); CHECK(std::fabs(prev - t.elapsed()/1000.0) < 0.2);
    p.pause(); CHECK(!p.playing()); const double held = p.positionSec(); spin(300);
    CHECK(p.positionSec() == held && std::fabs(held - prev) < 0.2);
    p.play(); p.seek(8.5); spin(500);
    CHECK(p.playing() && p.positionSec() >= 8.5 && p.positionSec() < 9.3);
    CHECK(color() == QColor(Qt::blue));
    p.stopForTransmit(); CHECK(!p.playing());
    p.seek(4.5); spin(200); CHECK(!p.playing() && color() == QColor(Qt::green));
    p.seek(11.0); p.play(); t.restart(); while (p.playing() && t.elapsed() < 5000) spin(20);
    std::printf("      last second took %lld ms\n", t.elapsed());
    CHECK(!p.playing() && t.elapsed() > 700 && t.elapsed() < 2500);
    CHECK(std::fabs(p.positionSec() - 12.0) < 0.01);
    p.play(); spin(300); CHECK(p.playing() && p.positionSec() < 1.0);   // starts over
    p.grab().save(QString::fromLocal8Bit(argc > 1 ? argv[1] : "player.png"));
    p.releaseSession(dir); CHECK(!p.playing());
    CHECK(QDir().rename(dir, dir + "_x")); p.refreshList();
    p.openSession(dir + "_x"); p.play(); p.hide(); CHECK(!p.playing());
    for (int i = 0; i < 60; ++i) { p.play(); p.seek(i % 11); QCoreApplication::processEvents(); }
    {   // sending on the air, with and without the local sound
        p.show(); p.seek(2.0); p.pause();
        bool air = false, en = false; int stops = 0; size_t got = 0; double lvl = 0; QString why;
        lyra::ui::PlayerDialog::OnAir a;
        a.enabled = [&] { return en; }; a.enable = [&](bool on) { en = on; };
        a.send = [&](std::vector<float> v) { if (!why.isEmpty()) return why; got = v.size(); air = true; return QString(); };
        a.sending = [&] { return air; }; a.stop = [&] { air = false; ++stops; };
        a.levelDb = [&] { return -3.0; }; a.setLevelDb = [&](double d) { lvl = d; }; a.maxSec = 5;
        p.setOnAir(a); CHECK(lvl == -3.0);
        QPushButton *send = nullptr; QCheckBox *hear = nullptr, *tx = nullptr;
        for (auto *b : p.findChildren<QPushButton *>()) if (b->text() == "Send on air") send = b;
        for (auto *c : p.findChildren<QCheckBox *>()) { if (c->text().startsWith("Hear")) hear = c; if (c->text() == "Enable TX") tx = c; }
        CHECK(send && hear && tx); if (!send || !hear || !tx) return 1;
        CHECK(!send->isEnabled()); tx->setChecked(true); CHECK(en && send->isEnabled());
        hear->setChecked(true); send->click(); spin(300);
        CHECK(got == 5u * 48000u && p.playing());                       // heard here too, 5 s cap
        p.stopForTransmit(); CHECK(p.playing());                        // our own over does not stop it
        hear->setChecked(false); CHECK(!p.playing() && air);            // silent, still sending
        hear->setChecked(true);  CHECK(p.playing()); p.play(); p.seek(9.0); CHECK(air && p.playing());
        air = false; spin(150); CHECK(!p.playing() && stops == 0);      // foot switch: quiet at once
        CHECK(p.positionSec() > 2.2 && p.positionSec() < 3.5);
        hear->setChecked(false); send->click(); spin(100); CHECK(air && !p.playing());
        send->click(); CHECK(!air && stops == 1 && !p.playing());       // Stop sending
        hear->setChecked(true); why = "no"; send->click(); CHECK(!air && !p.playing());
        why.clear(); send->click(); p.hide(); CHECK(!air && stops == 2 && !p.playing());
    }
    { auto *q = new lyra::ui::PlayerDialog; q->setRootProvider([&]{return root;}); q->openSession(dir + "_x"); q->show(); q->play(); spin(50); delete q; spin(200); }
    p.hide();
    std::printf(g_fail ? "test_player: %d FAILURE(S)\n" : "test_player: ALL PASS\n", g_fail);
    return g_fail ? 1 : 0;
}
