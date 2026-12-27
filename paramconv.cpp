#include "paramconv.h"
#include "ccd/ccd_constants.h"

#include <cmath>

namespace paramconv {

namespace {

constexpr int kTimeUnitsFinestFirst[] = {
    PSI_CCD_UNIT_NSEK,
    PSI_CCD_UNIT_MKS,
    PSI_CCD_UNIT_MSEK,
    PSI_CCD_UNIT_SEK,
    PSI_CCD_UNIT_MIN,
    PSI_CCD_UNIT_HOURS,
};

constexpr double kMaxUint16 = 65535.0;
constexpr double kRoundEpsilon = 1e-6;

} // namespace

double timeUnitToNs(int unit)
{
    switch (unit) {
    case PSI_CCD_UNIT_NSEK:  return 1.0;
    case PSI_CCD_UNIT_MKS:   return 1e3;
    case PSI_CCD_UNIT_MSEK:  return 1e6;
    case PSI_CCD_UNIT_SEK:   return 1e9;
    case PSI_CCD_UNIT_MIN:   return 60e9;
    case PSI_CCD_UNIT_HOURS: return 3600e9;
    }
    return 0.0;
}

TimeValue normalizeTime(double value, int unit)
{
    TimeValue result;
    const double inNs = value * timeUnitToNs(unit);
    if (!(inNs > 0.0))
        return result;

    for (int candidate : kTimeUnitsFinestFirst) {
        const double scaled = inNs / timeUnitToNs(candidate);
        const double rounded = std::round(scaled);
        if (rounded < 1.0 || rounded > kMaxUint16)
            continue;

        result.value = static_cast<uint16_t>(rounded);
        result.unit = static_cast<uint16_t>(candidate);
        result.rounded = std::abs(scaled - rounded) > kRoundEpsilon;
        result.ok = true;
        return result;
    }
    return result;
}

double timeToMs(uint16_t value, uint16_t unit)
{
    return value * timeUnitToNs(unit) / 1e6;
}

} // namespace paramconv
