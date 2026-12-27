#include "paramconv.h"
#include "ccd/ccd_constants.h"

#include <cmath>
#include <cstdio>

namespace {

int failures = 0;

void check(bool condition, const char* what)
{
    if (!condition) {
        ++failures;
        std::printf("FAIL: %s\n", what);
    }
}

bool near(double a, double b)
{
    return std::abs(a - b) < 1e-6;
}

} // namespace

int main()
{
    using namespace paramconv;

    {
        const TimeValue t = normalizeTime(0.5, PSI_CCD_UNIT_SEK);
        check(t.ok && t.value == 500 && t.unit == PSI_CCD_UNIT_MSEK && !t.rounded, "0.5 s -> 500 ms");
    }
    {
        const TimeValue t = normalizeTime(12.3, PSI_CCD_UNIT_MKS);
        check(t.ok && t.value == 12300 && t.unit == PSI_CCD_UNIT_NSEK && !t.rounded, "12.3 us -> 12300 ns");
    }
    {
        const TimeValue t = normalizeTime(70.0, PSI_CCD_UNIT_SEK);
        check(t.ok && t.value == 70 && t.unit == PSI_CCD_UNIT_SEK, "70 s stays in seconds (70000 ms > 65535)");
    }
    {
        const TimeValue t = normalizeTime(100.0, PSI_CCD_UNIT_MSEK);
        check(t.ok && t.value == 100 && t.unit == PSI_CCD_UNIT_MSEK, "100 ms stays in ms");
    }
    {
        const TimeValue t = normalizeTime(65535.0, PSI_CCD_UNIT_MSEK);
        check(t.ok && t.value == 65535 && t.unit == PSI_CCD_UNIT_MSEK, "upper bound 65535 ms");
    }
    {
        const TimeValue t = normalizeTime(2.0, PSI_CCD_UNIT_MIN);
        check(t.ok && t.value == 120 && t.unit == PSI_CCD_UNIT_SEK, "2 min -> 120 s");
    }
    {
        const TimeValue t = normalizeTime(1.0, PSI_CCD_UNIT_HOURS);
        check(t.ok && t.value == 3600 && t.unit == PSI_CCD_UNIT_SEK, "1 h -> 3600 s");
    }
    {
        const TimeValue t = normalizeTime(1.2345, PSI_CCD_UNIT_MSEK);
        check(t.ok && t.value == 1235 && t.unit == PSI_CCD_UNIT_MKS && t.rounded,
              "1.2345 ms -> 1235 us (rounded): ns does not fit");
    }
    {
        const TimeValue t = normalizeTime(0.0, PSI_CCD_UNIT_MSEK);
        check(!t.ok, "zero is invalid");
    }
    {
        const TimeValue t = normalizeTime(-5.0, PSI_CCD_UNIT_MSEK);
        check(!t.ok, "negative is invalid");
    }
    {
        const TimeValue t = normalizeTime(1e9, PSI_CCD_UNIT_HOURS);
        check(!t.ok, "value beyond uint16 in every unit is invalid");
    }
    {
        const TimeValue t = normalizeTime(100.0, 99);
        check(!t.ok, "unknown unit is invalid");
    }
    check(near(timeToMs(500, PSI_CCD_UNIT_MSEK), 500.0), "500 ms -> 500 ms");
    check(near(timeToMs(70, PSI_CCD_UNIT_SEK), 70000.0), "70 s -> 70000 ms");
    check(near(timeToMs(12300, PSI_CCD_UNIT_NSEK), 0.0123), "12300 ns -> 0.0123 ms");

    if (failures == 0)
        std::printf("ParamConvTest: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
