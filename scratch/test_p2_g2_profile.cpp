#include "wire/P2Session.h"

#include <QCoreApplication>
#include <QtEndian>
#include <cstdio>

namespace {

void putBe32(QByteArray &b, int off, quint32 v) {
    qToBigEndian<quint32>(v,
        reinterpret_cast<uchar *>(b.data() + off));
}

bool expect(bool condition, const char *what) {
    if (condition) return true;
    std::fprintf(stderr, "FAIL: %s\n", what);
    return false;
}

} // namespace

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    using namespace lyra::wire;

    bool ok = true;
    const auto *g2 = p2ProfileForModel(QStringLiteral("ANAN-G2"));
    ok &= expect(g2 != nullptr, "ANAN-G2 resolves to a P2 profile");
    ok &= expect(p2ProfileForModel(QStringLiteral("BRICK-SDR2")) ==
                     p2ProfileForModel(QStringLiteral("BRICK-SDR")),
                 "BRICK-SDR2 alias maps to the Brick profile");
    ok &= expect(p2ProfileForModel(QStringLiteral("BRICK-SDR")) != g2,
                 "Brick profile is not the Saturn/G2 profile");

    P2Session session;
    session.setProfile(g2);
    session.setDdcFrequencyHz(0, 7'100'000u);
    session.setDucFrequencyHz(14'100'000u);
    session.setTrxAntenna(2);
    session.setRxInput(P2RxInput::Ext1);
    session.setAdcAttenuation(0, 12);
    session.setAdcAttenuation(1, 7);

    QByteArray expectedHp(1444, char{0});
    expectedHp[4] = char{0x01};
    putBe32(expectedHp, 9, 248'162'987u); // 7.1 MHz phase word
    for (int ddc = 1; ddc < 10; ++ddc)
        putBe32(expectedHp, 9 + 4 * ddc, 492'830'720u);
    putBe32(expectedHp, 329, 492'830'720u);
    expectedHp[1432] = char{0x02}; // TX uses DUC 14.1 MHz: ANT2 + 30/20 LPF
    expectedHp[1433] = char{0x10};
    expectedHp[1434] = char{0x02}; // EXT1 + 9.5 MHz HPF = 0x0210
    expectedHp[1435] = char{0x10};
    expectedHp[1442] = char{7};
    expectedHp[1443] = char{12};
    ok &= expect(session.diagnosticHighPriorityPacket(true) == expectedHp,
                 "G2 high-priority packet matches golden bytes");

    const auto rxWordAt = [&session](quint32 hz) {
        session.setDdcFrequencyHz(0, hz);
        const QByteArray packet = session.diagnosticHighPriorityPacket(true);
        return static_cast<quint16>(
            (static_cast<quint8>(packet[1434]) << 8) |
            static_cast<quint8>(packet[1435]));
    };
    ok &= expect(rxWordAt(1'499'999u) == 0x1200,
                 "G2 RX below 1.5 MHz uses EXT1 plus HPF bypass");
    ok &= expect(rxWordAt(1'500'000u) == 0x0240,
                 "G2 RX 1.5 MHz uses the 1.5 MHz HPF");
    ok &= expect(rxWordAt(2'100'000u) == 0x0220,
                 "G2 RX 2.1 MHz switches to the 6.5 MHz HPF");
    ok &= expect(rxWordAt(5'500'000u) == 0x0210,
                 "G2 RX 5.5 MHz switches to the 9.5 MHz HPF");
    ok &= expect(rxWordAt(11'000'000u) == 0x0202,
                 "G2 RX 11 MHz switches to the 13 MHz HPF");
    ok &= expect(rxWordAt(22'000'000u) == 0x0204,
                 "G2 RX 22 MHz switches to the 20 MHz HPF");
    ok &= expect(rxWordAt(35'000'000u) == 0x0208,
                 "G2 RX 35 MHz switches to the 6 m BPF");

    const auto txWordAt = [&session](quint32 hz) {
        session.setDucFrequencyHz(hz);
        const QByteArray packet = session.diagnosticHighPriorityPacket(true);
        return static_cast<quint16>(
            (static_cast<quint8>(packet[1432]) << 8) |
            static_cast<quint8>(packet[1433]));
    };
    ok &= expect(txWordAt(2'500'000u) == 0x0280,
                 "G2 TX 2.5 MHz uses the 160 m LPF and ANT2");
    ok &= expect(txWordAt(8'000'000u) == 0x0220,
                 "G2 TX 8 MHz uses the 60/40 m LPF and ANT2");
    ok &= expect(txWordAt(24'000'000u) == 0x8200,
                 "G2 TX 24 MHz uses the 17/15 m LPF and ANT2");
    ok &= expect(txWordAt(35'600'001u) == 0x2200,
                 "G2 TX above 35.6 MHz uses the 6 m LPF and ANT2");

    session.setDdcAdc(0, 1);
    session.enableDdc(0, 192);
    QByteArray expectedDdc(1444, char{0});
    expectedDdc[4] = char{2};
    expectedDdc[7] = char{1};
    expectedDdc[17] = char{1};
    expectedDdc[18] = char{0};
    expectedDdc[19] = static_cast<char>(192);
    expectedDdc[22] = char{24};
    // DDC1 is filled even while disabled (deskHPSDR RECEIVERS slots).
    expectedDdc[23] = char{0};
    expectedDdc[24] = char{0};
    expectedDdc[25] = static_cast<char>(192);
    expectedDdc[28] = char{24};
    ok &= expect(session.diagnosticDdcSpecificPacket() == expectedDdc,
                 "G2 DDC-specific packet matches golden bytes");

    session.setRxInput(P2RxInput::Bypass);
    session.setHpfBypass(true);
    const QByteArray bypass = session.diagnosticHighPriorityPacket(true);
    const quint16 rxWord =
        (static_cast<quint8>(bypass[1434]) << 8) |
         static_cast<quint8>(bypass[1435]);
    ok &= expect(rxWord == 0x1400,
                 "BYPS connector and HPF bypass encode independently");

    P2Session unverified;
    const QByteArray noProfile =
        unverified.diagnosticHighPriorityPacket(true);
    ok &= expect(noProfile.mid(1432, 4) == QByteArray(4, char{0}),
                 "unverified model emits no Saturn Alex words");

    {
        P2Session att;
        att.setProfile(g2);
        att.setAdcAttenuation(0, 12);
        att.setAdcAttenuation(1, 7);
        att.setAttOnTx(true, 31);
        const QByteArray rxHp = att.diagnosticHighPriorityPacket(true);
        ok &= expect(static_cast<quint8>(rxHp[1442]) == 7 &&
                         static_cast<quint8>(rxHp[1443]) == 12,
                     "G2 RX ATT unchanged while not keyed");
        att.diagnosticArmHealthyTx(true, true, 64);
        const QByteArray txHp = att.diagnosticHighPriorityPacket(true);
        ok &= expect(static_cast<quint8>(txHp[1442]) == 31 &&
                         static_cast<quint8>(txHp[1443]) == 31,
                     "keyed+PA overlays ATT-on-TX on HP 1442/1443");
        const QByteArray duc = att.diagnosticDucSpecificPacket();
        ok &= expect(static_cast<quint8>(duc[58]) == 31 &&
                         static_cast<quint8>(duc[59]) == 31,
                     "keyed+PA DUC-specific ATT matches HP overlay");
        att.setAttOnTx(false, 31);
        const QByteArray txOff = att.diagnosticHighPriorityPacket(true);
        ok &= expect(static_cast<quint8>(txOff[1442]) == 7 &&
                         static_cast<quint8>(txOff[1443]) == 12,
                     "ATT-on-TX off leaves live RX ATT while keyed");
        att.setAttOnTx(true, 31);
        att.diagnosticArmHealthyTx(true, false, 64);
        const QByteArray noPa = att.diagnosticHighPriorityPacket(true);
        ok &= expect(static_cast<quint8>(noPa[1442]) == 31 &&
                         static_cast<quint8>(noPa[1443]) == 31,
                     "keyed without PA still protects the receivers");
    }

    // Enable PA off must mean no RF on every model: no drive, relay open.
    for (const char *key : {"BRICK3-SDR", "BRICK-SDR", "ANAN-7000DLE",
                            "ANAN-8000DLE", "ANVELINA-PRO3", "ANAN-10",
                            "ANAN-100", "ANAN-100D", "ANAN-200D", "ANAN-G2"}) {
        const auto *prof = p2ProfileForModel(QString::fromLatin1(key));
        P2Session p;
        p.setProfile(prof);
        p.setDdcFrequencyHz(0, 3'630'000u);
        p.setDucFrequencyHz(3'630'000u);
        p.setWireDriveProvider([]() { return 38; });
        auto relay = [](const QByteArray &h) {
            return (h[1432] & 0x08) || (h[1428] & 0x08);
        };
        const bool hasRelay = prof->alexEnableBits != 0 || prof->fixedTxFrontEnd;
        p.diagnosticArmHealthyTx(true, true, 38);
        QByteArray h = p.diagnosticHighPriorityPacket(true);
        ok &= expect(static_cast<quint8>(h[345]) == 38 && relay(h) == hasRelay,
                     "PA on: drive and T/R relay as before");
        p.diagnosticArmHealthyTx(true, false, 38);
        h = p.diagnosticHighPriorityPacket(true);
        ok &= expect(h[345] == 0, "PA off: no drive");
        ok &= expect(!relay(h) && h[1402] == 0, "PA off: T/R relay open");
        ok &= expect((h[4] & 0x02) != 0, "PA off: still keyed");
        p.setDriveWithoutPa(true);
        h = p.diagnosticHighPriorityPacket(true);
        ok &= expect(static_cast<quint8>(h[345]) == 38 && !relay(h),
                     "transverter slot, PA off: low-level drive, relay open");
        p.diagnosticArmHealthyTx(false, false, 0);
        h = p.diagnosticHighPriorityPacket(true);
        ok &= expect(h[345] == 0, "receive: no drive");
    }

    {
        P2Session gKeyed;
        gKeyed.setProfile(g2);
        gKeyed.setDdcFrequencyHz(0, 7'100'000u);
        gKeyed.setDucFrequencyHz(14'100'000u);
        gKeyed.diagnosticArmHealthyTx(true, true, 64);
        const QByteArray pkt = gKeyed.diagnosticHighPriorityPacket(true);
        ok &= expect(qFromBigEndian<quint32>(
                         reinterpret_cast<const uchar *>(pkt.constData() + 9)) ==
                         248'162'987u,
                     "G2 keyed DDC0 stays on the RX dial");
    }

    {
        const auto *brick = p2ProfileForModel(QStringLiteral("BRICK-SDR"));
        ok &= expect(brick != nullptr && brick->fixedTxFrontEnd,
                     "Brick profile uses a fixed TX front-end");
        P2Session b;
        b.setProfile(brick);
        b.setDdcFrequencyHz(0, 7'100'000u);
        b.setDucFrequencyHz(14'100'000u);
        const QByteArray rx = b.diagnosticHighPriorityPacket(true);
        ok &= expect(qFromBigEndian<quint32>(
                         reinterpret_cast<const uchar *>(rx.constData() + 9)) ==
                         248'162'987u,
                     "Brick RX DDC0 stays on the RX dial");
        b.diagnosticArmHealthyTx(true, true, 64);
        const QByteArray tx = b.diagnosticHighPriorityPacket(true);
        ok &= expect(qFromBigEndian<quint32>(
                         reinterpret_cast<const uchar *>(tx.constData() + 9)) ==
                         492'830'720u,
                     "Brick keyed DDC0 follows the DUC");
        ok &= expect(qFromBigEndian<quint32>(
                         reinterpret_cast<const uchar *>(tx.constData() + 329)) ==
                         492'830'720u,
                     "Brick keyed DUC phase word");
    }

    {
        const auto *a100 = p2ProfileForModel(QStringLiteral("ANAN-100"));
        const auto *a10 = p2ProfileForModel(QStringLiteral("ANAN-10"));
        const auto *a10e = p2ProfileForModel(QStringLiteral("ANAN-10E"));
        const auto *a100b = p2ProfileForModel(QStringLiteral("ANAN-100B"));
        const auto *hermes = p2ProfileForModel(QStringLiteral("HERMES"));
        const auto *a100d = p2ProfileForModel(QStringLiteral("ANAN-100D"));
        const auto *a200d = p2ProfileForModel(QStringLiteral("ANAN-200D"));
        ok &= expect(a100 != nullptr && a100->alexRxWord != g2->alexRxWord,
                     "ANAN-100 uses classic Alex HPF, not Saturn BPF");
        ok &= expect(a10 != nullptr && a10e == a10 && hermes == a10 &&
                         a10->adcCount == 1 && a10->txOnAirValidated &&
                         !a10->fixedTxFrontEnd && !a10->angeliaRxDdcSlots,
                     "ANAN-10 / 10E / HERMES: 1 ADC, classic Alex, Brick2 TX");
        ok &= expect(a100->adcCount == 1 && a100->txOnAirValidated &&
                         a100b == a100 && !a100->angeliaRxDdcSlots &&
                         a100->alexRxWord == a10->alexRxWord,
                     "ANAN-100 / 100B: 1 ADC Alex, Brick3 TX (not 2-ADC map)");
        ok &= expect(a100d != nullptr && a200d == a100d && a100d->adcCount == 2 &&
                         a100d->txOnAirValidated && a100d->angeliaRxDdcSlots &&
                         a100d->alexRxWord == a100->alexRxWord,
                     "ANAN-100D / 200D: 2-ADC classic Alex, Brick3 TX");
        const auto *a7000 = p2ProfileForModel(QStringLiteral("ANAN-7000DLE"));
        const auto *a8000 = p2ProfileForModel(QStringLiteral("ANAN-8000DLE"));
        ok &= expect(a7000 != nullptr && a7000 == a8000 &&
                         a7000->txOnAirValidated && a7000->adcCount == 2 &&
                         a7000->angeliaRxDdcSlots && !a7000->fixedTxFrontEnd,
                     "7000DLE / 8000DLE: Orion MkII BPF, on-air TX like 100D");

        // Alex1 TX image in RECEIVE ([1428..1429]) — deskHPSDR parity:
        // TX LPF + TX antenna (+ T/R relay when the PA is enabled).
        ok &= expect(a7000->alex1TxImageInRx && !a100d->alex1TxImageInRx &&
                         !g2->alex1TxImageInRx,
                     "Alex1 TX image in RX: Orion MkII only");
        {
            P2Session mk;
            mk.setProfile(a7000);
            mk.setDucFrequencyHz(14'200'000u);
            mk.setTrxAntenna(1);
            const auto alex1Hi = [&mk](bool run) {
                const QByteArray p = mk.diagnosticHighPriorityPacket(run);
                return static_cast<quint16>(
                    (static_cast<quint8>(p[1428]) << 8) |
                    static_cast<quint8>(p[1429]));
            };
            const quint16 txw = a7000->alexTxWord(14'200'000u, 1);
            ok &= expect(alex1Hi(true) == txw,
                         "RX, PA off: Alex1 carries TX LPF+ANT, no T/R relay");
            mk.diagnosticArmHealthyTx(false, false, 0);
            mk.setPaHold(true);
            ok &= expect(alex1Hi(true) == (txw | 0x0800),
                         "RX, PA on: Alex1 TX image adds the T/R relay");
            mk.diagnosticArmHealthyTx(true, true, 64);
            const QByteArray keyed = mk.diagnosticHighPriorityPacket(true);
            ok &= expect(keyed[1428] == keyed[1432] && keyed[1429] == keyed[1433],
                         "keyed: Alex1 upper still mirrors Alex0 TX");

            P2Session d100;
            d100.setProfile(a100d);
            d100.setDucFrequencyHz(14'200'000u);
            const QByteArray rx100 = d100.diagnosticHighPriorityPacket(true);
            ok &= expect(rx100[1428] == 0 && rx100[1429] == 0,
                         "100D receive: Alex1 upper unchanged (zero)");
        }

        P2Session classic;
        classic.setProfile(a100);
        classic.setRxInput(P2RxInput::Ext1);
        const auto classicRx = [&classic](quint32 hz) {
            classic.setDdcFrequencyHz(0, hz);
            const QByteArray packet = classic.diagnosticHighPriorityPacket(true);
            return static_cast<quint16>(
                (static_cast<quint8>(packet[1434]) << 8) |
                static_cast<quint8>(packet[1435]));
        };
        ok &= expect(classicRx(1'799'999u) == 0x1A00,
                     "classic RX below 1.8 MHz uses EXT1 plus HPF bypass");
        ok &= expect(classicRx(7'100'000u) == 0x0A20,
                     "classic RX 7.1 MHz uses the 6.5 MHz HPF (not Saturn 9.5)");
        ok &= expect(classicRx(11'000'000u) == 0x0A10,
                     "classic RX 11 MHz uses the 9.5 MHz HPF");
        // The jack needs its select bit AND the bypass relay, and lets go
        // of both while transmitting. A keyed packet must not depend on it.
        for (const char *key : {"ANAN-100D", "ANAN-100"}) {
            P2Session b;
            b.setProfile(p2ProfileForModel(QString::fromLatin1(key)));
            b.setDdcFrequencyHz(0, 3'630'000u);
            b.setDucFrequencyHz(3'630'000u);
            const auto route = [&b]() {
                return static_cast<quint8>(
                    b.diagnosticHighPriorityPacket(true)[1434]) & 0x0F;
            };
            ok &= expect(route() == 0x00, "TRX: receiver on the ANT jack");
            b.diagnosticArmHealthyTx(true, true, 20);
            const QByteArray keyedTrx = b.diagnosticHighPriorityPacket(true);
            b.diagnosticArmHealthyTx(false, false, 0);
            b.setRxInput(P2RxInput::Ext1);
            ok &= expect(route() == 0x0A, "RX2 / Ext1: select + relay");
            b.diagnosticArmHealthyTx(true, true, 20);
            ok &= expect(b.diagnosticHighPriorityPacket(true) == keyedTrx,
                         "transmit is the same whatever the RX input is");
            b.diagnosticArmHealthyTx(false, false, 0);
            ok &= expect(route() == 0x0A, "and it comes back on unkey");
            b.setRxInput(P2RxInput::Xvtr);
            ok &= expect(route() == 0x09, "XVTR: select + relay");
            b.setRxInput(P2RxInput::Bypass);
            ok &= expect(route() == 0x08, "Bypass: relay only");
        }
        // Brick3: the RX2 jack is only on converter 2, so the RX2 choice
        // moves the main receiver there and throws no relay.
        {
            P2Session b;
            b.setProfile(p2ProfileForModel(QStringLiteral("BRICK3-SDR")));
            b.enablePrimaryRx(192);
            b.setDdcFrequencyHz(0, 14'200'000u);
            b.setDucFrequencyHz(14'200'000u);
            b.setAdcAttenuation(0, 7);
            b.setAdcAttenuation(1, 0);
            const auto rx1Adc = [&b]() {     // DDC2's converter byte
                return static_cast<int>(static_cast<quint8>(
                    b.diagnosticDdcSpecificPacket()[17 + 6 * 2]));
            };
            const QByteArray trxDdc = b.diagnosticDdcSpecificPacket();
            const QByteArray trxHp = b.diagnosticHighPriorityPacket(true);
            b.diagnosticArmHealthyTx(true, true, 20);
            const QByteArray keyed = b.diagnosticHighPriorityPacket(true);
            b.diagnosticArmHealthyTx(false, false, 0);
            ok &= expect(rx1Adc() == 0, "Brick3 TRX: converter 1");

            b.setRxInput(P2RxInput::Ext1);
            ok &= expect(rx1Adc() == 1, "Brick3 RX2: converter 2");
            const QByteArray hp = b.diagnosticHighPriorityPacket(true);
            ok &= expect((static_cast<quint8>(hp[1434]) & 0x0F) == 0,
                         "Brick3 RX2: no relay route");
            ok &= expect(hp[1442] == 7, "Brick3 RX2: the RX step moves along");
            b.diagnosticArmHealthyTx(true, true, 20);
            ok &= expect(b.diagnosticHighPriorityPacket(true) == keyed,
                         "Brick3 RX2: transmit is the same");
            b.diagnosticArmHealthyTx(false, false, 0);

            b.setDiversityArmed(true);
            const QByteArray div = b.diagnosticDdcSpecificPacket();
            ok &= expect(div[17] == 0 && div[23] == 1,
                         "Brick3 RX2: diversity still mixes both converters");
            b.setDiversityArmed(false);
            b.armSubSecondaryDdcs(192, 21'074'000u);
            ok &= expect(rx1Adc() == 1, "Brick3 RX2: holds with SUB on");
            b.disarmSubSecondaryDdcs();

            b.setRxInput(P2RxInput::Trx);
            ok &= expect(b.diagnosticDdcSpecificPacket() == trxDdc &&
                             b.diagnosticHighPriorityPacket(true) == trxHp,
                         "Brick3 TRX: exactly as before");
        }
    }

    // Front-end filter readout (display only) — decoded from the same
    // words the HP packet sends.
    {
        const auto *mk = p2ProfileForModel(QStringLiteral("ANAN-7000DLE"));
        const auto *cl = p2ProfileForModel(QStringLiteral("ANAN-200D"));
        const auto *br = p2ProfileForModel(QStringLiteral("BRICK-SDR"));
        const QString mk20 = describeP2FrontEnd(
            mk, 14'200'000u, 14'200'000u, P2RxInput::Trx, false, 1);
        ok &= expect(mk20.contains(QStringLiteral("20-15 m BPF")) &&
                         mk20.contains(QStringLiteral("30/20 m LPF")) &&
                         mk20.contains(QStringLiteral("ANT1")),
                     "7000 @ 20 m: 20-15 m BPF, 30/20 m LPF, ANT1");
        const QString cl40 = describeP2FrontEnd(
            cl, 7'100'000u, 7'100'000u, P2RxInput::Trx, false, 2);
        ok &= expect(cl40.contains(QStringLiteral("6.5 MHz HPF")) &&
                         cl40.contains(QStringLiteral("60/40 m LPF")) &&
                         cl40.contains(QStringLiteral("ANT2")),
                     "200D @ 40 m: 6.5 MHz HPF, 60/40 m LPF, ANT2");
        ok &= expect(describeP2FrontEnd(cl, 7'100'000u, 7'100'000u,
                                        P2RxInput::Trx, true, 1)
                         .contains(QStringLiteral("HPF bypassed")),
                     "HPF bypass shows as bypassed");
        ok &= expect(describeP2FrontEnd(br, 7'100'000u, 7'100'000u,
                                        P2RxInput::Trx, false, 1) ==
                         QStringLiteral("Onboard filters (automatic)"),
                     "BrickSDR: onboard filters (automatic)");
        ok &= expect(describeP2FrontEnd(nullptr, 1u, 1u,
                                        P2RxInput::Trx, false, 1).isEmpty(),
                     "no profile: empty readout");
    }

    // PureSignal keyed on an Orion MkII / Saturn BPF board: BPF1 is
    // bypassed (bit 12, no band filter) in the Alex0 RX word. Unkeyed or
    // PS off keeps the band filter; classic Alex HPF boards keep their HPF.
    {
        const auto alex0Rx = [](const QByteArray &p) {
            return static_cast<quint16>(
                (static_cast<quint8>(p[1434]) << 8) |
                static_cast<quint8>(p[1435]));
        };
        for (const char *key : {"ANAN-7000DLE", "ANAN-G2"}) {
            P2Session s;
            s.setProfile(p2ProfileForModel(QString::fromLatin1(key)));
            s.setDdcFrequencyHz(0, 7'100'000u);
            s.setDucFrequencyHz(7'100'000u);
            s.setPureSignalArmed(true);
            const quint16 armedRx = alex0Rx(s.diagnosticHighPriorityPacket(true));
            ok &= expect((armedRx & 0x1000) == 0 && (armedRx & 0x0010),
                         "MkII/Saturn PS armed, not keyed: 9.5 MHz BPF kept");
            s.diagnosticArmHealthyTx(true, true, 64);
            const quint16 keyedRx = alex0Rx(s.diagnosticHighPriorityPacket(true));
            ok &= expect((keyedRx & 0x1000) && (keyedRx & 0x007E) == 0,
                         "MkII/Saturn PS keyed: BPF1 bypassed, no band filter");
            s.setPureSignalArmed(false);
            const quint16 noPsRx = alex0Rx(s.diagnosticHighPriorityPacket(true));
            ok &= expect((noPsRx & 0x1000) == 0 && (noPsRx & 0x0010),
                         "MkII/Saturn keyed without PS: 9.5 MHz BPF kept");
        }
        P2Session c;
        c.setProfile(p2ProfileForModel(QStringLiteral("BRICK3-SDR")));
        c.setDdcFrequencyHz(0, 7'100'000u);
        c.setDucFrequencyHz(7'100'000u);
        c.setPureSignalArmed(true);
        c.diagnosticArmHealthyTx(true, true, 64);
        const quint16 classicRx = alex0Rx(c.diagnosticHighPriorityPacket(true));
        ok &= expect((classicRx & 0x1000) == 0 && (classicRx & 0x0020),
                     "classic Alex PS keyed: 6.5 MHz HPF kept");
    }

    std::printf(ok ? "PASS: P2 G2 golden packets\n"
                   : "FAIL: P2 G2 golden packets\n");
    return ok ? 0 : 1;
}
