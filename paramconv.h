#ifndef PARAMCONV_H
#define PARAMCONV_H

#include <cstdint>

// Pure conversions of device parameters (no Qt widgets, no device access).
// Shared by GUI and device code; covered by test/ParamConvTest.
namespace paramconv {

// Factor of a time unit (PSI_CCD_UNIT_*) to nanoseconds; 0 for unknown unit.
double timeUnitToNs(int unit);

struct TimeValue {
    uint16_t value = 0;
    uint16_t unit = 0;      // PSI_CCD_UNIT_*
    bool rounded = false;   // true if the input was rounded to an integer
    bool ok = false;
};

// Picks the finest time unit in which the value fits into uint16 (1..65535)
// and rounds it to an integer. E.g. 0.5 s -> 500 ms, 12.3 us -> 12300 ns.
TimeValue normalizeTime(double value, int unit);

// Milliseconds of a time value; used for timeouts.
double timeToMs(uint16_t value, uint16_t unit);

} // namespace paramconv

#endif // PARAMCONV_H
