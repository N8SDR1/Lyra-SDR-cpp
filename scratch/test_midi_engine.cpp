// MIDI engine test: no hardware, no radio.  See src/midi/MidiEngine.h.
// Arguments: mapping files to check as well.

#include "midi/MidiEngine.h"
#include "midi/MidiLights.h"

#include <QFile>

#include <cstdio>

using namespace lyra::midi;

static int fails = 0, checks = 0;
#define CHECK(...) do { ++checks; if (!(__VA_ARGS__)) { ++fails; \
    std::printf("FAIL line %d: %s\n", __LINE__, #__VA_ARGS__); } } while (0)

using L = QStringList;
static qint64 gNow = 100000;

struct Rig : MidiRig {
    L log;
    QHash<QString, QString> st;
    bool m = false, t = false;
    int step = 100;
    void command(const QString &c) override { log << c; }
    QString state(const QString &p) override { return st.value(p); }
    bool mox() override { return m; }
    void setMox(bool on) override { m = on; log << (on ? "MOX1" : "MOX0"); }
    bool tune() override { return t; }
    void setTune(bool on) override { t = on; m = on; log << (on ? "TUN1" : "TUN0"); }
    void tuneVfo(int v, int c, int s) override {
        log << QStringLiteral("vfo%1 %2 %3").arg(v).arg(c).arg(s);
    }
    void copyVfo(const QString &h) override { log << QStringLiteral("copy ") + h; }
    bool two = false;
    L live;                              // messages on the air
    bool twoTone() override { return two; }
    void setTwoTone(bool on) override { two = m = on; log << (on ? "TWO1" : "TWO0"); }
    bool messageActive(const QString &w) override { return live.contains(w); }
    void startMessage(const QString &w, int f) override {
        live << w; log << QStringLiteral("%1 %2").arg(w).arg(f);
    }
    bool stopMessage(const QString &w) override { return live.removeAll(w) > 0; }
    int stepHz() override { return step; }
    void setStepHz(int h) override { step = h; }
    void setLevel(const QString &w, double p) override {
        log << QStringLiteral("%1=%2").arg(w).arg(p, 0, 'f', 3);
    }
    void band(const QString &b) override { log << QStringLiteral("band ") + b; }
    L take() { const L l = log; log.clear(); return l; }
};

static Mapping M(const char *act, const char *arg = "", double lo = 0,
                 double hi = 0, const char *type = "any") {
    Mapping m;
    m.number = 1;
    m.action = QString::fromLatin1(act);
    m.arg = QString::fromLatin1(arg);
    m.min = lo;
    m.max = hi;
    m.type = QString::fromLatin1(type);
    return m;
}

struct Bench {
    Rig r;
    MidiEngine e{&r};
    explicit Bench(const Mapping &m) {
        e.setClock([] { return gNow; });
        e.setMappings({m});
    }
    void map(const Mapping &m) { e.setMappings({m}); r.take(); }
    void note(int v, int n = 1) { e.handle(QStringLiteral("note"), 0, n, v); }
    void cc(int v) { e.handle(QStringLiteral("cc"), 0, 1, v); }
};

static void keying() {
    {   // Press keys, release un-keys, repeats are ignored
        Bench b(M("ptt"));
        b.note(127); b.note(100);
        CHECK(b.r.take() == L{"MOX1"});
        b.note(0); b.note(0);
        CHECK(b.r.take() == L{"MOX0"});
        // Transmitting from the screen already: not ours to steal or drop
        b.r.m = true;
        b.note(127); b.note(0);
        CHECK(b.r.take().isEmpty());
        CHECK(!b.e.unkey());
        CHECK(b.r.m);
    }
    // Unplugged while keyed, for every way of keying
    for (const Mapping &m : {M("ptt"), M("mox"), M("toggle", "trx:0,"),
                             M("raw", "trx:0,{b};"), M("raw", "trx:0,true;")}) {
        Bench b(m);
        b.note(127);
        CHECK(b.r.m);
        CHECK(b.e.unkey());
        CHECK(!b.r.m);
        CHECK(!b.e.unkey());
    }
    for (const Mapping &m : {M("tune"), M("tune", "hold"),
                             M("toggle", "tune:0,"), M("raw", "tune:0,{b};")}) {
        Bench b(m);
        b.note(127);
        CHECK(b.r.t);
        CHECK(b.e.unkey());
        CHECK(!b.r.t);
    }
    {   // Mapping edited or removed while the button is held
        Bench b(M("ptt"));
        b.note(127);
        b.e.setMappings({});
        CHECK(!b.r.m);
    }
    {   // A fixed "off" command never keys
        Bench b(M("raw", "trx:0,false;"));
        b.note(127);
        CHECK(b.r.take().isEmpty());
    }
    {   // Quick re-key: the end of the last over must not disown the new key
        Bench b(M("mox"));
        b.note(127);
        gNow += 5000;
        b.note(0); b.note(127);
        CHECK(!b.r.m);
        gNow += 50;
        b.note(127);
        b.e.noteMoxOff();
        CHECK(b.r.m);
        CHECK(b.e.unkey());
        CHECK(!b.r.m);
        // Keyed here, dropped on screen, keyed on screen: unplug leaves it be
        b.note(127);
        gNow += 5000;
        b.r.m = false;
        b.e.noteMoxOff();
        b.r.m = true;
        CHECK(!b.e.unkey());
        CHECK(b.r.m);
    }
    {   // Keying refused by the radio: the next press tries again
        Bench b(M("mox"));
        b.note(127);
        b.r.m = false;
        gNow += 3000;
        b.r.take();
        b.note(127);
        CHECK(b.r.take() == L{"MOX1"});
    }
    {   // A held PTT is still ours after a late end-of-over
        Bench b(M("ptt"));
        b.note(127);
        gNow += 9000;
        b.e.noteMoxOff();
        b.note(0);
        CHECK(!b.r.m);
    }
}

static void messages() {
    {   // 2-tone: press on, press off, dropped on unplug, not over a live TX
        Bench b(M("two_tone"));
        b.note(127); b.note(0); b.note(127);
        CHECK(b.r.take() == L{"TWO1", "TWO0"});
        b.note(127);
        CHECK(b.e.unkey());
        CHECK(!b.r.two && !b.r.m);
        b.r.m = true;
        b.r.take();
        b.note(127);
        CHECK(b.r.take().isEmpty());
        CHECK(!b.e.unkey());
        CHECK(b.r.m);
    }
    // Every message stops on unplug, also after a gap in the carrier
    for (const Mapping &m : {M("wf_id"), M("cw_macro", "3"), M("voice_clip", "F3")}) {
        Bench b(m);
        b.note(127); b.note(0);
        CHECK(b.r.live.size() == 1);
        gNow += 20000;
        b.e.noteMoxOff();
        CHECK(b.e.unkey());
        CHECK(b.r.live.isEmpty());
        CHECK(!b.e.unkey());
    }
    {   // Not started here: unplugging leaves it alone
        Bench b(M("wf_id"));
        b.r.live << "wfid";
        CHECK(!b.e.unkey());
        CHECK(b.r.live.size() == 1);
        b.note(127);                     // pressing it turns it off
        CHECK(b.r.live.isEmpty());
        b.note(127);
        CHECK(b.r.live.size() == 1);
    }
    {
        Bench b(M("cw_macro", "F12")); b.note(127);
        CHECK(b.r.take() == L{"cw 12"});
        for (const char *bad : {"", "0", "13", "cq"}) {
            b.map(M("cw_macro", bad)); b.note(127);
            CHECK(b.r.take().isEmpty());
        }
        b.r.live = L{"wfid", "cw", "voice"};
        b.map(M("message_stop")); b.note(127); b.note(0);
        CHECK(b.r.live.isEmpty());
    }
    {   // Plain Lyra functions
        Bench b(M("vox"));
        b.r.st["lyra_vox:"] = "true";
        b.note(127); b.note(0);
        CHECK(b.r.take() == L{"lyra_vox:false;"});
        b.map(M("profile", "My DX, loud")); b.note(127); b.note(0);
        CHECK(b.r.take() == L{"lyra_profile:My DX, loud;"});
        b.map(M("panel_tuner")); b.note(127); b.note(0);
        CHECK(b.r.take() == L{"lyra_panel:tuner;"});
        b.map(M("zoom", "", 1, 16)); b.cc(0); b.cc(1); b.cc(1); b.cc(127);
        CHECK(b.r.take() == L{"lyra_zoom:1;", "lyra_zoom:1.1;", "lyra_zoom:16;"});
        b.map(M("zoom_encoder", "", 1, 16));
        b.r.st["lyra_zoom:"] = "1.0";
        b.cc(1); b.cc(127);              // up half a step; already fully out
        CHECK(b.r.take() == L{"lyra_zoom:1.5;", "lyra_zoom:1;"});
        b.map(M("zoom_encoder", "0.1", 1, 16));
        b.r.st["lyra_zoom:"] = "15.95";
        b.cc(1);
        CHECK(b.r.take() == L{"lyra_zoom:16;"});
        b.map(M("zoom_in")); b.note(127); b.note(0);
        CHECK(b.r.take() == L{"lyra_zoom_step:in;"});
        b.map(M("zoom_set", "4")); b.note(127);
        CHECK(b.r.take() == L{"lyra_zoom:4;"});
        b.r.st["lyra_nnr:"] = "false";
        b.map(M("nnr")); b.note(127); b.note(0);
        CHECK(b.r.take() == L{"lyra_nnr:true;"});
        b.map(M("nnr_model", "premium")); b.note(127);
        CHECK(b.r.take() == L{"lyra_nnr_model:premium;"});
        b.map(M("nr_mode")); b.note(127);
        CHECK(b.r.take() == L{"lyra_nr_mode:;"});
        b.map(M("clear_peaks")); b.note(127);
        CHECK(b.r.take() == L{"lyra_clear_peaks;"});
        b.map(M("replay")); b.note(127); b.note(0); b.note(127);
        CHECK(b.r.take() == (L{"lyra_replay;", "lyra_replay;"}));
        b.map(M("replay_stop")); b.note(127);
        CHECK(b.r.take() == L{"lyra_replay_stop;"});
        b.map(M("replay_save")); b.note(127);
        CHECK(b.r.take() == L{"lyra_replay_save;"});
        b.map(M("mic_gain", "", -20, 40)); b.cc(0); b.cc(127);
        CHECK(b.r.take() == L{"lyra_mic_gain:-20;", "lyra_mic_gain:40;"});
    }
}

static void wheels() {
    Bench b(M("vfo_a_step"));
    b.cc(1); b.cc(126); b.cc(0);
    CHECK(b.r.take() == L{"vfo0 1 0", "vfo0 -1 0"});
    Mapping f = M("vfo_b_step", "25");
    f.fast = true;
    b.map(f);
    b.cc(5); b.cc(125);
    CHECK(b.r.take() == L{"vfo1 5 25", "vfo1 -3 25"});
    CHECK(MidiEngine::wheelClicks(65, "offset") == 1);
    CHECK(MidiEngine::wheelClicks(63, "offset") == -1);
    CHECK(MidiEngine::wheelClicks(3, "signmag") == 3);
    CHECK(MidiEngine::wheelClicks(67, "signmag") == -3);
    b.map(M("rit_encoder", "", -9999, 9999));
    b.r.st["rit_offset:0,"] = "9995";
    b.cc(1);
    CHECK(b.r.take() == L{"rit_offset:0,9999;"});
    b.r.st.clear();
    b.cc(1);                         // value not known: do nothing
    CHECK(b.r.take().isEmpty());
    Mapping lock = M("vfo_lock");
    lock.number = 2;
    b.e.setMappings({M("vfo_a_step"), lock});
    b.note(127, 2); b.note(0, 2); b.cc(1);
    CHECK(b.r.take().isEmpty());
    b.note(127, 2); b.cc(1);
    CHECK(b.r.take().size() == 1);
}

static void knobs() {
    Bench b(M("drive", "", 0, 100));
    b.cc(0); b.cc(127); b.cc(127);
    CHECK(b.r.take() == L{"drive:0,0;", "drive:0,100;"});
    b.map(M("drive", "", 0, 50));
    b.cc(127);
    CHECK(b.r.take() == L{"drive:0,50;"});
    b.map(M("volume", "", -60, 0));
    b.cc(0); b.cc(127);
    CHECK(b.r.take() == L{"rx1=0.000", "rx1=1.000"});
    b.map(M("raw", "agc_gain:0,0,{s};", 0, 120));
    b.cc(127);
    CHECK(b.r.take() == L{"agc_gain:0,120;"});
    b.map(M("raw", "volume:{s};", -60, 0));
    b.cc(127);
    CHECK(b.r.take() == L{"rx1=1.000"});
}

static void buttons() {
    Bench b(M("noise_reduction"));
    b.r.st["rx_nr_enable:0,"] = "true";
    b.note(127); b.note(0);
    CHECK(b.r.take() == L{"rx_nr_enable:0,false;"});
    b.r.st["modulation:0,"] = "DIGU";
    b.map(M("mode_next")); b.note(9);
    CHECK(b.r.take() == L{"modulation:0,lsb;"});
    b.r.st["modulation:0,"] = "LSB";
    b.map(M("mode_prev")); b.note(9);
    CHECK(b.r.take() == L{"modulation:0,digu;"});
    b.r.st["rx_filter_band:0,"] = "-2900,-100";
    b.map(M("filter_wider")); b.note(9);
    CHECK(b.r.take() == L{"rx_filter_band:0,0,2850;"});
    b.map(M("step_up")); b.note(9);
    CHECK(b.r.step == 500);
    b.r.step = 12500; b.note(9);
    CHECK(b.r.step == 12500);
    b.map(M("step_down")); b.note(9);
    CHECK(b.r.step == 10000);
    b.r.step = 1; b.note(9);
    CHECK(b.r.step == 1);
    b.map(M("band", "40m")); b.note(9);
    CHECK(b.r.take() == L{"band 40m"});
    b.map(M("band_up")); b.note(9);
    CHECK(b.r.take() == L{"band up"});
    b.map(M("rit_zero")); b.note(9);
    CHECK(b.r.take() == L{"rit_offset:0,0;"});
    Mapping m = M("split", "", 0, 0, "cc");
    m.channel = 2;
    b.map(m);
    CHECK(b.e.handle("note", 2, 1, 9).isEmpty());
    CHECK(b.e.handle("cc", 1, 1, 9).isEmpty());
    CHECK(b.e.handle("cc", 2, 1, 9).size() == 1);
}

static void files(int argc, char **argv) {
    CHECK(!parseMappingFile("{oops").error.isEmpty());
    CHECK(!parseMappingFile(R"({"format":"other","mappings":[]})").error.isEmpty());
    CHECK(!parseMappingFile(
        R"({"format":"tcimidi-settings","schema":2,"mappings":[]})").error.isEmpty());
    const auto f = parseMappingFile(
        R"([{"number":5,"action":"drive"},{"action":"drive"},)"
        R"({"number":6,"action":"zzz"},{"number":300}])");
    CHECK(f.error.isEmpty());
    CHECK(f.mappings.size() == 1);
    CHECK(f.skipped.size() == 3);
    CHECK(!f.mappings.isEmpty() && f.mappings[0].max == 100);
    for (int i = 1; i < argc; ++i) {
        QFile q(QString::fromLocal8Bit(argv[i]));
        CHECK(q.open(QIODevice::ReadOnly));
        const auto p = parseMappingFile(q.readAll());
        std::printf("%s: %d controls, %d skipped %s\n", argv[i],
                    int(p.mappings.size()), int(p.skipped.size()),
                    qPrintable(p.error));
        CHECK(p.error.isEmpty());
        CHECK(p.skipped.isEmpty());
        CHECK(!p.mappings.isEmpty());
        CHECK(toJson(parseMappingFile(writeMappingFile(p.mappings, "x")).mappings)
              == toJson(p.mappings));
        // Every control through every value, then unplug: nothing left keyed
        Rig r;
        MidiEngine e(&r);
        e.setMappings(p.mappings);
        for (const auto &m : p.mappings)
            for (int v = 0; v < 128; ++v)
                e.handle(m.type == "note" ? "note" : "cc", 0, m.number, v);
        e.unkey();
        CHECK(!r.m);
        CHECK(!r.t);
    }
}

static void lights() {
    Rig r;
    L sent; bool ok = true;
    MidiLights li;
    li.setClock([] { return gNow; });
    auto send = [&](const QString &k, int c, int n, int v) {
        sent << QStringLiteral("%1 %2 %3 %4").arg(k).arg(c).arg(n).arg(v); return ok; };
    auto go = [&](const QVector<Mapping> &m, bool lock = false) {
        sent.clear(); const bool good = li.update(m, r, lock, send); CHECK(good == ok);
        return sent; };
    auto at = [](Mapping m, int num, int ch = -1) { m.number = num; m.channel = ch; return m; };
    const QVector<Mapping> nr{at(M("noise_reduction"), 20)};
    CHECK(go(nr).isEmpty());                       // state not known: leave it alone
    r.st["rx_nr_enable:0,"] = "false";
    CHECK(go(nr) == L{"note 0 20 0"});             // starts dark
    CHECK(go(nr).isEmpty());                       // only changes
    r.st["rx_nr_enable:0,"] = "true";
    CHECK(go(nr) == L{"note 0 20 127"});
    // Sent straight back: not a press. A release always counts.
    CHECK(li.isEcho("note", 0, 20, 127));
    CHECK(!li.isEcho("note", 0, 20, 0) && !li.isEcho("note", 0, 21, 127));
    gNow += 200;
    CHECK(!li.isEcho("note", 0, 20, 127));         // a real press later on
    li.input("note", 0, 20);                       // pressed: light it again
    CHECK(go(nr) == L{"note 0 20 127"});
    li.input("cc", 3, 20);                         // really a CC on channel 4
    CHECK(go(nr) == (L{"cc 3 20 127", "note 0 20 0"}));
    CHECK(go({}) == L{"cc 3 20 0"});               // mapping removed
    li.forget();
    // Fixed channel and type; transmit, tune, lock, mode, AGC
    r.m = true;
    Mapping px = at(M("mox", "", 0, 0, "cc"), 5, 2);
    CHECK(go({px}) == L{"cc 2 5 127"});
    r.m = false;
    CHECK(go({px}) == L{"cc 2 5 0"});
    li.forget();
    CHECK(go({at(M("vfo_lock"), 6)}, true) == L{"note 0 6 127"});
    li.forget();
    r.st["modulation:0,"] = "USB"; r.st["agc_mode:0,"] = "fast";
    CHECK(go({at(M("modulation", "usb"), 1), at(M("modulation", "lsb"), 2),
              at(M("agc_fast"), 3), at(M("agc_slow"), 4)})
          == (L{"note 0 1 127", "note 0 2 0", "note 0 3 127", "note 0 4 0"}));
    li.forget();
    // Two functions on one button: lit when either is on
    r.st["rx_nb_enable:0,"] = "false";
    CHECK(go({at(M("noise_blanker"), 20, 0), at(M("noise_reduction"), 20, 0)})
          == L{"cc 0 20 127"});
    li.forget();
    // No light: knobs, one-shots, and typed commands that are not ours
    for (const char *a : {"volume", "band_up", "memory", "panel_ps", "zoom_in", "none"})
        CHECK(lightFor(M(a), r, false) == -1);
    r.st["drive:0,"] = "true";
    CHECK(lightFor(M("toggle", "drive:0,"), r, false) == -1);
    CHECK(lightFor(M("toggle", "rx_nr_enable:0,"), r, false) == 1);
    r.m = true; CHECK(lightFor(M("toggle", "trx:0,"), r, false) == 1);
    // Closing turns off what is lit; a failed send stops
    go(nr); sent.clear(); li.allOff(send);
    CHECK(sent.size() == 1);
    CHECK(sent.first().endsWith(" 0"));
    ok = false; go(nr);
    CHECK(sent.size() == 1);
}

int main(int argc, char **argv) {
    lights();
    keying();
    messages();
    wheels();
    knobs();
    buttons();
    files(argc, argv);
    std::printf("%d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}
