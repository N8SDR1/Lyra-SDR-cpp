// Keyboard shortcuts: matching, holding, letting go, saving.  No radio.
#include "keys/KeyShortcuts.h"

#include <QCoreApplication>
#include <QKeyEvent>
#include <QSettings>
#include <QTemporaryDir>

#include <cstdio>

using namespace lyra::keys;

static int fails = 0;
#define CHECK(c, m) do { const bool ok_ = (c); \
    std::printf("%s  %s\n", ok_ ? "ok  " : "FAIL", m); if (!ok_) ++fails; } while (0)

struct Rig : lyra::midi::MidiRig {
    QStringList log; bool m = false, t = false; double lv = 0.5; int step = 100;
    void command(const QString &c) override { log << c; }
    QString state(const QString &p) override { return p.startsWith("drive") ? "20" : QString(); }
    bool mox() override { return m; }
    void setMox(bool on) override { m = on; log << (on ? "MOX1" : "MOX0"); }
    bool tune() override { return t; }
    void setTune(bool on) override { t = m = on; log << (on ? "TUN1" : "TUN0"); }
    void tuneVfo(int v, int c, int) override { log << QStringLiteral("vfo%1 %2").arg(v).arg(c); }
    void copyVfo(const QString &) override {}
    bool twoTone() override { return false; }
    void setTwoTone(bool) override {}
    bool messageActive(const QString &) override { return false; }
    void startMessage(const QString &, int) override {}
    bool stopMessage(const QString &) override { return false; }
    int  stepHz() override { return step; }
    void setStepHz(int h) override { step = h; }
    void setLevel(const QString &w, double p) override { lv = p; log << QStringLiteral("%1=%2").arg(w).arg(p, 0, 'f', 2); }
    double level(const QString &) override { return lv; }
    void band(const QString &b) override { log << QStringLiteral("band ") + b; }
};

static QKeyEvent ev(QEvent::Type t, int key, Qt::KeyboardModifiers mods, quint32 scan, bool rep = false) {
    return QKeyEvent(t, key, mods, scan, 0, 0, QString(), rep);
}

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    QTemporaryDir tmp;
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, tmp.path());
    app.setOrganizationName("LyraTest"); app.setApplicationName("keys_test");
    const auto P = QEvent::KeyPress; const auto R = QEvent::KeyRelease;
    const auto none = Qt::NoModifier;

    auto own = std::make_unique<Rig>(); Rig *r = own.get();
    KeyShortcuts k(std::move(own));
    auto mk = [](QKeyCombination c, const char *a, const char *arg = "", double v = 0, bool d = false) {
        Shortcut s; s.key = c; s.action = a; s.arg = arg; s.value = v; s.down = d; return s; };
    k.setShortcuts({mk(Qt::Key_F13, "band", "40m"),
                    mk(Qt::SHIFT | Qt::Key_Exclam, "ptt"),
                    mk(Qt::Key_K, "mox"),
                    mk(Qt::Key_PageUp, "vfo_a_step"),
                    mk(Qt::Key_PageDown, "vfo_a_step", "", 0, true),
                    mk(Qt::Key_V, "rx1_louder"),
                    mk(Qt::Key_D, "drive", "", 15),
                    mk(Qt::CTRL | Qt::Key_L, "band_up")});
    auto press = [&](int key, Qt::KeyboardModifiers m, quint32 sc, bool rep = false, bool typing = false, bool blocked = false) {
        auto e = ev(P, key, m, sc, rep); return k.press(&e, typing, blocked); };
    auto rel = [&](int key, Qt::KeyboardModifiers m, quint32 sc, bool rep = false) {
        auto e = ev(R, key, m, sc, rep); return k.release(&e); };
    auto took = [&] { const QStringList l = r->log; r->log.clear(); return l; };

    CHECK(press(Qt::Key_F13, none, 100) && took() == QStringList{"band 40m"}, "a key runs its action");
    CHECK(press(Qt::Key_F13, none, 100, true) && took().isEmpty(), "holding it does not repeat a button");
    CHECK(rel(Qt::Key_F13, none, 100) && took().isEmpty(), "its release is used up");
    CHECK(!press(Qt::Key_F14, none, 101) && !rel(Qt::Key_F14, none, 101), "other keys pass through");
    CHECK(!press(Qt::Key_F13, Qt::ControlModifier, 100), "Ctrl makes it another key");

    // PTT on Shift+1, Shift let go first: the release arrives as plain "1".
    CHECK(press(Qt::Key_Exclam, Qt::ShiftModifier, 2) && r->m, "PTT key transmits");
    press(Qt::Key_1, none, 2, true);
    CHECK(r->m, "still on while held");
    CHECK(rel(Qt::Key_1, none, 2) && !r->m, "lets go although Shift went up first");
    took();
    press(Qt::Key_Exclam, Qt::ShiftModifier, 2);
    k.releaseHeld();
    CHECK(!r->m, "switching to another program drops a held PTT");
    CHECK(!rel(Qt::Key_1, none, 2), "a late release does nothing");
    press(Qt::Key_K, none, 37); rel(Qt::Key_K, none, 37);
    CHECK(r->m, "MOX key latches");
    k.releaseHeld();
    CHECK(r->m, "and stays on when Lyra is not in front");
    k.shutdown();
    CHECK(!r->m, "closing Lyra drops it");
    press(Qt::Key_Exclam, Qt::ShiftModifier, 2);
    k.setShortcuts(QVector<Shortcut>(k.shortcuts()));
    CHECK(!r->m, "changing the list while keyed drops transmit");
    press(Qt::Key_Exclam, Qt::ShiftModifier, 2);
    k.setEnabled(false);
    CHECK(!r->m && !press(Qt::Key_F13, none, 100), "switching shortcuts off drops it and stops them");
    k.setEnabled(true); took();

    press(Qt::Key_PageUp, none, 73); press(Qt::Key_PageUp, none, 73, true); rel(Qt::Key_PageUp, none, 73);
    CHECK((took() == QStringList{"vfo0 1", "vfo0 1"}), "tuning up, repeats while held, one click each");
    press(Qt::Key_PageDown, none, 81); rel(Qt::Key_PageDown, none, 81);
    CHECK(took() == QStringList{"vfo0 -1"}, "tuning down");
    press(Qt::Key_V, none, 47); rel(Qt::Key_V, none, 47);
    CHECK(took() == QStringList{"rx1=0.55"}, "volume up is 3 dB");
    press(Qt::Key_D, none, 32); rel(Qt::Key_D, none, 32); press(Qt::Key_D, none, 32); rel(Qt::Key_D, none, 32);
    CHECK((took() == QStringList{"drive:0,15;", "drive:0,15;"}), "a level key sets it every time");

    CHECK(!press(Qt::Key_K, none, 37, false, true) && !r->m, "typing a K in a text box does not transmit");
    CHECK(press(Qt::Key_F13, none, 100, false, true), "F-keys work while typing"); rel(Qt::Key_F13, none, 100);
    CHECK(!press(Qt::Key_F13, none, 100, false, false, true), "nothing runs with a dialog in front");
    auto so = ev(QEvent::ShortcutOverride, Qt::Key_L, Qt::ControlModifier, 38);
    CHECK(k.overrides(&so, false, false), "a shortcut beats a menu key");

    CHECK(!KeyShortcuts::refusal(Qt::Key_Escape, false).isEmpty(), "Esc is refused");
    CHECK(!KeyShortcuts::refusal(Qt::Key_Space, true).isEmpty()
          && KeyShortcuts::refusal(Qt::Key_Space, false).isEmpty(), "Space only when it is not PTT");
    CHECK(KeyShortcuts::refusal(Qt::Key_F13, true).isEmpty(), "F13 is fine");
    CHECK(!KeyShortcuts::builtInUse(Qt::Key_F3).isEmpty(), "F3 is known to be in use");

    KeyShortcuts again(std::make_unique<Rig>());
    bool same = again.shortcuts().size() == k.shortcuts().size();
    for (int i = 0; same && i < k.shortcuts().size(); ++i) {
        const Shortcut &a = again.shortcuts()[i], &b = k.shortcuts()[i];
        same = a.key == b.key && a.action == b.action && a.arg == b.arg
               && a.value == b.value && a.down == b.down;
        if (!same) std::printf("      differs: %s / %s\n", qPrintable(keyName(a.key)), qPrintable(keyName(b.key)));
    }
    CHECK(same, "the list survives a restart");

    std::printf(fails ? "test_key_shortcuts: %d FAILED\n" : "test_key_shortcuts: ALL PASS\n", fails);
    return fails != 0;
}
