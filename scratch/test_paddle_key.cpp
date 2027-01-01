// PaddleKey: a paddle in a Protocol 2 radio's jack -> transmit / receive.
#include "tx/PaddleKey.h"
#include "tx/PttLine.h"
#include "wire/P2TxPackets.h"
#include <cstdio>
using K = lyra::tx::PaddleKey;
using A = K::Act;
static int bad = 0;
#define CHECK(c, m) do { if (!(c)) { std::printf("FAIL: %s\n", m); ++bad; } \
                         else std::printf("ok  : %s\n", m); } while (0)
int main() {
    { K k; CHECK(k.tick(7, true, true, 0).act == A::None, "lines already up at connect do not key");
      CHECK(k.tick(0, true, true, 10).act == A::None, "and letting go releases nothing"); }
    { K k; k.tick(0, true, false, 0);
      auto o = k.tick(2, true, false, 10);
      CHECK(o.touched && o.act == A::None, "dot alone: touched, waits for the radio");
      CHECK(k.tick(3, true, false, 12).act == A::Press, "radio keys: transmit");
      CHECK(k.tick(1, true, false, 60).act == A::None, "held through the hang");
      CHECK(k.tick(0, true, false, 360).act == A::Release, "receive after the hang"); }
    { K k; k.tick(0, true, false, 0);
      CHECK(k.tick(5, true, false, 10).act == A::Press, "dash and PTT in one report"); }
    { K k; k.tick(0, true, false, 0);
      CHECK(k.tick(1, true, false, 10).act == A::None, "foot switch ignored when not allowed");
      K h; h.tick(0, true, true, 0);
      CHECK(h.tick(1, true, true, 10).act == A::Press, "foot switch keys when allowed"); }
    { K k; k.tick(0, true, false, 0);      // as logged on a Brick3
      CHECK(k.tick(1, true, false, 5000).act == A::None, "PTT first, no paddle yet: waits");
      CHECK(k.tick(5, true, false, 5011).act == A::Press, "dash 11 ms later: transmit");
      CHECK(k.tick(1, true, false, 6000).act == A::None, "between elements: stays");
      CHECK(k.tick(3, true, false, 6100).act == A::None, "next element: no second press");
      CHECK(k.tick(1, true, false, 6200).act == A::None, "hang");
      CHECK(k.tick(0, true, false, 6500).act == A::Release, "receive");
      k.tick(1, true, false, 20000);
      CHECK(k.tick(3, true, false, 20009).act == A::Press, "keys again after a long pause"); }
    { K k; k.tick(0, false, true, 0);
      CHECK(k.tick(3, false, true, 10).act == A::None, "keyer off (SSB, Inhibit): never keys"); }
    { K k; k.tick(0, true, false, 0); k.tick(3, true, false, 10);
      CHECK(k.tick(3, false, false, 20).act == A::Release, "keyer switched off while keyed: lets go");
      CHECK(k.tick(3, true, false, 30).act == A::None, "a held paddle does not key again"); }
    // The radio's PTT input (foot switch).
    {
        using L = lyra::tx::PttLine; using P = L::Act;
        L l;
        CHECK(l.tick(true) == P::HeldAtConnect, "PTT already on at connect: not a press");
        CHECK(l.tick(true) == P::None, "still held: nothing");
        CHECK(l.tick(false) == P::Release, "let go");
        CHECK(l.tick(true) == P::Press, "pressed again: transmit");
        l.reset();
        CHECK(l.tick(true) == P::HeldAtConnect, "reconnected while held: not a press");
        L n;
        CHECK(n.tick(false) == P::None && n.tick(true) == P::Press, "normal start, first press keys");
        CHECK(n.tick(true) == P::None && n.tick(false) == P::Release, "and releases");
    }
    // Paddle in the radio's jack (issue #30).
    {
        lyra::tx::CwKeyerConfig k;
        k.on = true; k.reverse = true; k.modeB = true;
        k.speedWpm = 25; k.weight = 50; k.hangMs = 300; k.rfDelayMs = 65;
        k.sidetoneLevel = 64; k.sidetoneHz = 700;
        lyra::wire::P2DucConfig d;
        lyra::wire::applyCwKeyer(d, k);
        const QByteArray p = lyra::wire::P2TxPackets::encodeDucSpecific(d);
        const auto b = [&p](int i) { return static_cast<quint8>(p[i]); };
        CHECK(b(5) == 0xBE, "keyer on: CW, reverse, iambic B, sidetone, break-in");
        CHECK(b(6) == 64 && b(7) == 0x02 && b(8) == 0xBC, "sidetone level and 700 Hz");
        CHECK(b(9) == 25 && b(10) == 50, "speed and weight");
        CHECK(b(11) == 0x01 && b(12) == 0x2C, "hang 300 ms");
        CHECK(b(13) == 36, "RF delay limited to 900 / WPM");
        k.on = false;
        lyra::wire::applyCwKeyer(d, k);
        const QByteArray off = lyra::wire::P2TxPackets::encodeDucSpecific(d);
        const QByteArray plain = lyra::wire::P2TxPackets::encodeDucSpecific({});
        CHECK(off == plain, "keyer off: packet exactly as before");
    }

    std::printf("%s\n", bad ? "TEST FAILED" : "ALL PASS");
    return bad ? 1 : 0;
}
