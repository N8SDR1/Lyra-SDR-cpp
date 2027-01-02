// Lyra — Profile JSON (de)serialize.  See Profile.h.

#include "profile/Profile.h"

#include <QCoreApplication>

namespace lyra::profile {

QJsonObject Profile::toJson() const {
    QJsonObject o;
    o["schemaVersion"] = schemaVersion;
    o["rxBandwidth"]   = rxBandwidth;
    o["txBandwidth"]   = txBandwidth;
    o["bwLocked"]      = bwLocked;
    o["filterLow"]     = filterLow;
    o["txFilterLow"]   = txFilterLow;
    o["micSource"]     = micSource;
    o["micGainDb"]     = micGainDb;
    o["micBoost"]      = micBoost;
    o["lineIn"]        = lineIn;
    o["lineInGainDb"]  = lineInGainDb;
    o["tuneDriveMode"]    = tuneDriveMode;
    o["fixedTuneDrivePct"] = fixedTuneDrivePct;
    o["tuneDrivePct"]  = tuneDrivePct;
    o["txDriveLevel"]  = txDriveLevel;
    o["tciRxGainDb"]   = tciRxGainDb;
    o["vac1Enabled"]     = vac1Enabled;
    o["vac1AutoDigital"] = vac1AutoDigital;
    o["vac1RxGainDb"]    = vac1RxGainDb;
    o["vac1TxGainDb"]    = vac1TxGainDb;
    o["vac1LatencyMs"]   = vac1LatencyMs;   // v5 #158
    o["vac1VacSize"]     = vac1VacSize;      // v5 #158
    o["vac2Enabled"]     = vac2Enabled;      // v6 #103
    o["vac2AutoDigital"] = vac2AutoDigital;
    o["vac2RxGainDb"]    = vac2RxGainDb;
    o["vac2TxGainDb"]    = vac2TxGainDb;
    o["vac2LatencyMs"]   = vac2LatencyMs;
    o["vac2VacSize"]     = vac2VacSize;
    o["agcMode"]       = agcMode;
    o["autoMuteOnTx"]  = autoMuteOnTx;
    o["alcMaxGainLinear"]     = alcMaxGainLinear;
    o["levelerOn"]            = levelerOn;
    o["levelerMaxGainLinear"] = levelerMaxGainLinear;
    o["levelerDecayMs"]       = levelerDecayMs;
    o["phrotEnabled"]  = phrotEnabled;       // v4 #109
    o["phrotVoiceOn"]  = phrotVoiceOn;
    o["phrotVoiceHz"]  = phrotVoiceHz;
    o["fmDeviationHz"] = fmDeviationHz;       // v4 #107
    o["ctcssEnabled"]  = ctcssEnabled;        // v4 #107
    o["ctcssToneHz"]   = ctcssToneHz;         // v4 #107
    o["amCarrierPct"]  = amCarrierPct;        // v4 #93
    o["txTimeoutSec"]  = txTimeoutSec;
    o["txTimeoutBypass"] = txTimeoutBypass;
    // Native rack blobs (#49 v3) — omit empties to keep pre-rack profiles
    // byte-clean on disk.
    if (!eq.isEmpty())         o["eq"]         = eq;
    if (!speech.isEmpty())     o["speech"]     = speech;
    if (!combinator.isEmpty()) o["combinator"] = combinator;
    if (!plate.isEmpty())      o["plate"]      = plate;
    return o;
}

Profile Profile::fromJson(const QString &name, const QJsonObject &o) {
    Profile p;
    p.name = name;
    // Tolerant: a missing key keeps the struct default (forward/backward
    // compatible across schemaVersion bumps).
    if (o.contains("schemaVersion")) p.schemaVersion = o["schemaVersion"].toInt(p.schemaVersion);
    if (o.contains("rxBandwidth"))   p.rxBandwidth   = o["rxBandwidth"].toInt(p.rxBandwidth);
    if (o.contains("txBandwidth"))   p.txBandwidth   = o["txBandwidth"].toInt(p.txBandwidth);
    if (o.contains("bwLocked"))      p.bwLocked      = o["bwLocked"].toBool(p.bwLocked);
    if (o.contains("filterLow"))     p.filterLow     = o["filterLow"].toInt(p.filterLow);
    if (o.contains("txFilterLow"))
        p.txFilterLow = o["txFilterLow"].toInt(p.txFilterLow);
    else if (o.contains("filterLow"))
        p.txFilterLow = p.filterLow;
    if (o.contains("micSource"))     p.micSource     = o["micSource"].toString(p.micSource);
    if (o.contains("micGainDb"))     p.micGainDb     = o["micGainDb"].toDouble(p.micGainDb);
    if (o.contains("micBoost"))      p.micBoost      = o["micBoost"].toBool(p.micBoost);
    if (o.contains("lineIn"))        p.lineIn        = o["lineIn"].toBool(p.lineIn);
    if (o.contains("lineInGainDb"))  p.lineInGainDb  = o["lineInGainDb"].toDouble(p.lineInGainDb);
    if (o.contains("tuneDriveMode")) p.tuneDriveMode = o["tuneDriveMode"].toInt(p.tuneDriveMode);
    else if (o.contains("useTuneDrive"))   // legacy (#74): true → tune mode
        p.tuneDriveMode = o["useTuneDrive"].toBool() ? 1 : 0;
    if (o.contains("fixedTuneDrivePct")) p.fixedTuneDrivePct = o["fixedTuneDrivePct"].toInt(p.fixedTuneDrivePct);
    if (o.contains("tuneDrivePct"))  p.tuneDrivePct  = o["tuneDrivePct"].toInt(p.tuneDrivePct);
    if (o.contains("txDriveLevel"))  p.txDriveLevel  = o["txDriveLevel"].toInt(p.txDriveLevel);
    if (o.contains("tciRxGainDb"))   p.tciRxGainDb   = o["tciRxGainDb"].toDouble(p.tciRxGainDb);
    // "tciTxGainDb" (retired) is ignored if present in an older profile.
    if (o.contains("vac1Enabled"))     p.vac1Enabled     = o["vac1Enabled"].toBool(p.vac1Enabled);
    if (o.contains("vac1AutoDigital")) p.vac1AutoDigital = o["vac1AutoDigital"].toBool(p.vac1AutoDigital);
    if (o.contains("vac1RxGainDb"))    p.vac1RxGainDb    = o["vac1RxGainDb"].toDouble(p.vac1RxGainDb);
    if (o.contains("vac1TxGainDb"))    p.vac1TxGainDb    = o["vac1TxGainDb"].toDouble(p.vac1TxGainDb);
    if (o.contains("vac1LatencyMs"))   p.vac1LatencyMs   = o["vac1LatencyMs"].toInt(p.vac1LatencyMs);
    if (o.contains("vac1VacSize"))     p.vac1VacSize     = o["vac1VacSize"].toInt(p.vac1VacSize);
    if (o.contains("vac2Enabled"))     p.vac2Enabled     = o["vac2Enabled"].toBool(p.vac2Enabled);
    if (o.contains("vac2AutoDigital")) p.vac2AutoDigital = o["vac2AutoDigital"].toBool(p.vac2AutoDigital);
    if (o.contains("vac2RxGainDb"))    p.vac2RxGainDb    = o["vac2RxGainDb"].toDouble(p.vac2RxGainDb);
    if (o.contains("vac2TxGainDb"))    p.vac2TxGainDb    = o["vac2TxGainDb"].toDouble(p.vac2TxGainDb);
    if (o.contains("vac2LatencyMs"))   p.vac2LatencyMs   = o["vac2LatencyMs"].toInt(p.vac2LatencyMs);
    if (o.contains("vac2VacSize"))     p.vac2VacSize     = o["vac2VacSize"].toInt(p.vac2VacSize);
    if (o.contains("agcMode"))       p.agcMode       = o["agcMode"].toString(p.agcMode);
    if (o.contains("autoMuteOnTx"))  p.autoMuteOnTx  = o["autoMuteOnTx"].toBool(p.autoMuteOnTx);
    if (o.contains("alcMaxGainLinear"))     p.alcMaxGainLinear     = o["alcMaxGainLinear"].toDouble(p.alcMaxGainLinear);
    if (o.contains("levelerOn"))            p.levelerOn            = o["levelerOn"].toBool(p.levelerOn);
    if (o.contains("levelerMaxGainLinear")) p.levelerMaxGainLinear = o["levelerMaxGainLinear"].toDouble(p.levelerMaxGainLinear);
    if (o.contains("levelerDecayMs"))       p.levelerDecayMs       = o["levelerDecayMs"].toInt(p.levelerDecayMs);
    if (o.contains("phrotEnabled"))  p.phrotEnabled  = o["phrotEnabled"].toBool(p.phrotEnabled);
    if (o.contains("phrotVoiceOn"))  p.phrotVoiceOn  = o["phrotVoiceOn"].toBool(p.phrotVoiceOn);
    if (o.contains("phrotVoiceHz"))  p.phrotVoiceHz  = o["phrotVoiceHz"].toDouble(p.phrotVoiceHz);
    if (o.contains("fmDeviationHz")) p.fmDeviationHz = o["fmDeviationHz"].toDouble(p.fmDeviationHz);
    if (o.contains("ctcssEnabled"))  p.ctcssEnabled  = o["ctcssEnabled"].toBool(p.ctcssEnabled);
    if (o.contains("ctcssToneHz"))   p.ctcssToneHz   = o["ctcssToneHz"].toDouble(p.ctcssToneHz);
    if (o.contains("amCarrierPct"))  p.amCarrierPct  = o["amCarrierPct"].toDouble(p.amCarrierPct);
    if (o.contains("txTimeoutSec"))  p.txTimeoutSec  = o["txTimeoutSec"].toInt(p.txTimeoutSec);
    if (o.contains("txTimeoutBypass")) p.txTimeoutBypass = o["txTimeoutBypass"].toBool(p.txTimeoutBypass);
    if (o.contains("eq"))         p.eq         = o["eq"].toObject();
    if (o.contains("speech"))     p.speech     = o["speech"].toObject();
    if (o.contains("combinator")) p.combinator = o["combinator"].toObject();
    if (o.contains("plate"))      p.plate      = o["plate"].toObject();
    return p;
}

bool Profile::sameValues(const Profile &b) const {
    auto dEq = [](double x, double y) {
        // operator-facing dB/levels; 1e-6 is far below any audible step.
        return (x - y) < 1e-6 && (y - x) < 1e-6;
    };
    return rxBandwidth == b.rxBandwidth
        && txBandwidth == b.txBandwidth
        && bwLocked == b.bwLocked
        && filterLow == b.filterLow
        && txFilterLow == b.txFilterLow
        && micSource == b.micSource
        && dEq(micGainDb, b.micGainDb)
        && micBoost == b.micBoost
        && lineIn == b.lineIn
        && dEq(lineInGainDb, b.lineInGainDb)
        && tuneDriveMode == b.tuneDriveMode
        && fixedTuneDrivePct == b.fixedTuneDrivePct
        // tuneDrivePct / txDriveLevel deliberately excluded — per-band
        // (BandMemory), not profile fields (see Profile.h).
        && dEq(tciRxGainDb, b.tciRxGainDb)
        && vac1Enabled == b.vac1Enabled
        && vac1AutoDigital == b.vac1AutoDigital
        && dEq(vac1RxGainDb, b.vac1RxGainDb)
        && dEq(vac1TxGainDb, b.vac1TxGainDb)
        && vac1LatencyMs == b.vac1LatencyMs
        && vac1VacSize == b.vac1VacSize
        && vac2Enabled == b.vac2Enabled
        && vac2AutoDigital == b.vac2AutoDigital
        && dEq(vac2RxGainDb, b.vac2RxGainDb)
        && dEq(vac2TxGainDb, b.vac2TxGainDb)
        && vac2LatencyMs == b.vac2LatencyMs
        && vac2VacSize == b.vac2VacSize
        && agcMode == b.agcMode
        && autoMuteOnTx == b.autoMuteOnTx
        && dEq(alcMaxGainLinear, b.alcMaxGainLinear)
        && levelerOn == b.levelerOn
        && dEq(levelerMaxGainLinear, b.levelerMaxGainLinear)
        && levelerDecayMs == b.levelerDecayMs
        && phrotEnabled == b.phrotEnabled
        && phrotVoiceOn == b.phrotVoiceOn
        && (!phrotVoiceOn || dEq(phrotVoiceHz, b.phrotVoiceHz))   // kept, not used, while off
        && dEq(fmDeviationHz, b.fmDeviationHz)
        && ctcssEnabled == b.ctcssEnabled
        && dEq(ctcssToneHz, b.ctcssToneHz)
        && dEq(amCarrierPct, b.amCarrierPct)
        && txTimeoutSec == b.txTimeoutSec
        && txTimeoutBypass == b.txTimeoutBypass
        // Native rack blobs — QJsonObject has value equality, so any EQ /
        // Speech / Combinator / Plate change flags the profile ● modified
        // (operator-confirmed 2026-06-16: dirty-tracking includes the rack).
        && eq == b.eq
        && speech == b.speech
        && combinator == b.combinator
        && plate == b.plate;
}

QStringList Profile::changesTo(const Profile &live) const {
    QStringList out;
    const auto tr = [](const char *s) {
        return QCoreApplication::translate("Profile", s);
    };
    const auto line = [&out](const QString &name, const QString &was,
                             const QString &now) {
        out << QStringLiteral("%1: %2 → %3").arg(name, was, now);
    };
    const auto onOff = [&](const QString &name, bool was, bool now) {
        if (was != now)
            line(name, was ? tr("on") : tr("off"), now ? tr("on") : tr("off"));
    };
    const auto whole = [&](const QString &name, int was, int now,
                           const char *unit) {
        if (was != now)
            line(name, QString::number(was) + QLatin1String(unit),
                 QString::number(now) + QLatin1String(unit));
    };
    const auto real = [&](const QString &name, double was, double now,
                          const char *unit) {
        if (was - now < 1e-6 && now - was < 1e-6) return;   // as sameValues()
        QString a = QString::number(was, 'f', 1);
        QString b = QString::number(now, 'f', 1);
        if (a == b) {            // too close for one decimal: show the detail
            a = QString::number(was, 'g', 8);
            b = QString::number(now, 'g', 8);
        }
        line(name, a + QLatin1String(unit), b + QLatin1String(unit));
    };
    const auto text = [&](const QString &name, const QString &was,
                          const QString &now) {
        if (was != now) line(name, was, now);
    };
    const auto mic = [&](const QString &token) {
        if (token == QLatin1String("mic1"))   return tr("Mic In");
        if (token == QLatin1String("tci"))    return tr("TCI");
        if (token == QLatin1String("micpc"))  return tr("PC Soundcard (VAC1)");
        if (token == QLatin1String("micpc2")) return tr("PC Soundcard (VAC2)");
        return token;
    };
    const auto agc = [&](const QString &token) {
        if (token == QLatin1String("off"))  return tr("Off");
        if (token == QLatin1String("fast")) return tr("Fast");
        if (token == QLatin1String("med"))  return tr("Medium");
        if (token == QLatin1String("slow")) return tr("Slow");
        return token;
    };
    const auto tune = [&](int mode) {
        if (mode == 0) return tr("TX Drive slider");
        if (mode == 1) return tr("Tune slider");
        if (mode == 2) return tr("Fixed drive");
        return QString::number(mode);
    };
    // A rack stage is one block here: name it, and say so if it was
    // switched in or out.
    const auto rack = [&](const QString &name, const QJsonObject &was,
                          const QJsonObject &now) {
        if (was == now) return;
        const auto key = QStringLiteral("bypass");
        if (was.contains(key) && now.contains(key)
            && was[key].toBool() != now[key].toBool()) {
            onOff(name, !was[key].toBool(), !now[key].toBool());
            QJsonObject rest = was;
            rest[key] = now[key];
            if (rest == now) return;     // only the bypass moved
        }
        out << tr("%1: settings changed").arg(name);
    };

    whole(tr("RX bandwidth"), rxBandwidth, live.rxBandwidth, " Hz");
    whole(tr("TX bandwidth"), txBandwidth, live.txBandwidth, " Hz");
    onOff(tr("Lock TX/RX bandwidth"), bwLocked, live.bwLocked);
    whole(tr("RX filter low"), filterLow, live.filterLow, " Hz");
    whole(tr("TX filter low"), txFilterLow, live.txFilterLow, " Hz");
    text(tr("Mic source"), mic(micSource), mic(live.micSource));
    real(tr("Mic gain"), micGainDb, live.micGainDb, " dB");
    onOff(tr("20 dB mic boost"), micBoost, live.micBoost);
    onOff(tr("Line In"), lineIn, live.lineIn);
    real(tr("Line In gain"), lineInGainDb, live.lineInGainDb, " dB");
    text(tr("Tune drive"), tune(tuneDriveMode), tune(live.tuneDriveMode));
    whole(tr("Fixed tune drive"), fixedTuneDrivePct, live.fixedTuneDrivePct, " %");
    real(tr("TCI RX-out gain"), tciRxGainDb, live.tciRxGainDb, " dB");
    onOff(tr("VAC1"), vac1Enabled, live.vac1Enabled);
    onOff(tr("VAC1 auto for digital"), vac1AutoDigital, live.vac1AutoDigital);
    real(tr("VAC1 RX gain"), vac1RxGainDb, live.vac1RxGainDb, " dB");
    real(tr("VAC1 TX gain"), vac1TxGainDb, live.vac1TxGainDb, " dB");
    whole(tr("VAC1 latency"), vac1LatencyMs, live.vac1LatencyMs, " ms");
    whole(tr("VAC1 buffer size"), vac1VacSize, live.vac1VacSize, "");
    onOff(tr("VAC2"), vac2Enabled, live.vac2Enabled);
    onOff(tr("VAC2 auto for digital"), vac2AutoDigital, live.vac2AutoDigital);
    real(tr("VAC2 RX gain"), vac2RxGainDb, live.vac2RxGainDb, " dB");
    real(tr("VAC2 TX gain"), vac2TxGainDb, live.vac2TxGainDb, " dB");
    whole(tr("VAC2 latency"), vac2LatencyMs, live.vac2LatencyMs, " ms");
    whole(tr("VAC2 buffer size"), vac2VacSize, live.vac2VacSize, "");
    text(tr("AGC"), agc(agcMode), agc(live.agcMode));
    onOff(tr("Auto-mute on TX"), autoMuteOnTx, live.autoMuteOnTx);
    real(tr("ALC max gain"), alcMaxGainLinear, live.alcMaxGainLinear, "");
    onOff(tr("Leveler"), levelerOn, live.levelerOn);
    real(tr("Leveler max gain"), levelerMaxGainLinear, live.levelerMaxGainLinear, "");
    whole(tr("Leveler decay"), levelerDecayMs, live.levelerDecayMs, " ms");
    onOff(tr("PHROT"), phrotEnabled, live.phrotEnabled);
    onOff(tr("PHROT my voice"), phrotVoiceOn, live.phrotVoiceOn);
    if (phrotVoiceOn && live.phrotVoiceOn)
        real(tr("PHROT voice frequency"), phrotVoiceHz, live.phrotVoiceHz, " Hz");
    real(tr("FM deviation"), fmDeviationHz, live.fmDeviationHz, " Hz");
    onOff(tr("CTCSS tone"), ctcssEnabled, live.ctcssEnabled);
    real(tr("CTCSS frequency"), ctcssToneHz, live.ctcssToneHz, " Hz");
    real(tr("AM carrier"), amCarrierPct, live.amCarrierPct, " %");
    whole(tr("TX safety timeout"), txTimeoutSec, live.txTimeoutSec, " s");
    onOff(tr("Bypass TX safety timeout"), txTimeoutBypass, live.txTimeoutBypass);
    rack(tr("Equalizer"), eq, live.eq);
    rack(tr("Speech processing"), speech, live.speech);
    rack(tr("Combinator"), combinator, live.combinator);
    rack(tr("Plate"), plate, live.plate);

    // A field added to sameValues() but not here must still be reported.
    if (out.isEmpty() && !sameValues(live)) out << tr("Other settings changed");
    return out;
}

}  // namespace lyra::profile
