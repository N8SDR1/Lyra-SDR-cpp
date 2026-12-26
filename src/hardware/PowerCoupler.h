// Lyra — forward / reverse power sensor constants per Protocol 2 model.
//
// The radio reports raw 12-bit detector counts.  Watts are
//     V = (raw - offset) / 4095 * vref,   W = V^2 / bridge
// and vref, bridge and offset depend on the radio's sensor board.

#pragma once

#include <QString>
#include <algorithm>

namespace lyra::hardware {

struct PowerCoupler {
    double vref;
    double bridgeFwd;
    double bridgeRev;
    double bridgeRev6m;
    int    offFwd;
    int    offRev;

    static double watts(int raw, int offset, double vref, double bridge)
    {
        const double v = (std::max)(0.0, double(raw) - offset) / 4095.0 * vref;
        return v * v / bridge;
    }
    double forwardW(int raw) const
    { return watts(raw, offFwd, vref, bridgeFwd); }
    double reverseW(int raw, bool sixMetres) const
    { return watts(raw, offRev, vref, sixMetres ? bridgeRev6m : bridgeRev); }

    // Identifies the forward scale a saved meter calibration was made on.
    QString basis() const
    {
        return QStringLiteral("%1/%2/%3").arg(vref).arg(bridgeFwd).arg(offFwd);
    }
};

inline bool isModel(const QString &key, const char *name)
{
    return key.compare(QLatin1String(name), Qt::CaseInsensitive) == 0;
}

// Hermes / Angelia class sensor: both Bricks and the ANAN-10 / 100 series.
inline constexpr PowerCoupler kHermesCoupler{3.3, 0.095, 0.095, 0.5, 6, 3};

inline PowerCoupler powerCouplerFor(const QString &key)
{
    if (isModel(key, "ANAN-G2") || isModel(key, "ANAN-G2-1K")
        || isModel(key, "ANAN-7000DLE") || isModel(key, "ANVELINA-PRO3")
        || isModel(key, "RED-PITAYA"))
        return {5.0, 0.12, 0.15, 0.7, 32, 28};
    if (isModel(key, "ANAN-8000DLE") || isModel(key, "ORIONMKII"))
        return {5.0, 0.08, 0.08, 0.08, 18, 16};
    if (isModel(key, "ANAN-200D"))
        return {5.0, 0.108, 0.108, 0.5, 6, 3};
    return kHermesCoupler;
}

// What Lyra used up to v0.25.56, when it saved no basis next to the meter
// calibration: these five models were read with the Hermes values.
inline PowerCoupler powerCouplerBefore02557(const QString &key)
{
    if (isModel(key, "ANAN-7000DLE") || isModel(key, "ANVELINA-PRO3")
        || isModel(key, "RED-PITAYA") || isModel(key, "ANAN-8000DLE")
        || isModel(key, "ORIONMKII"))
        return kHermesCoupler;
    return powerCouplerFor(key);
}

} // namespace lyra::hardware
