#include <stdint.h>
#include <stdio.h>
#include "gas_counter_policy.h"
#include "gas_pulse_policy.h"
#include "threshold_policy.h"
#include "threshold_key_policy.h"

static int failures;
#define CHECK(condition) do { if (!(condition)) { \
    printf("FAIL line %d: %s\n", __LINE__, #condition); failures++; \
} } while (0)

int main(void)
{
    CHECK(GasCounterDelta(100, 90) == 10);
    CHECK(GasCounterDelta(4, UINT32_MAX - 5) == 10);
    CHECK(GasCounterDelta(0, UINT32_MAX) == 1);

    {
        GasPulseState state = {4095, 0};
        CHECK(!GasPulseSample(&state, 530, 300, 50));
        CHECK(GasPulseSample(&state, 917, 300, 50));
        CHECK(!GasPulseSample(&state, 852, 300, 50));
        CHECK(!GasPulseSample(&state, 1490, 300, 50));
        CHECK(!GasPulseSample(&state, 1190, 300, 50));
        CHECK(!state.armed);
        CHECK(!GasPulseSample(&state, 1189, 300, 50));
        CHECK(state.armed);
        CHECK(GasPulseSample(&state, 1491, 300, 50));
    }

    {
        GasPulseState state = {4095, 0};
        CHECK(!GasPulseSample(&state, 432, 300, 50));
        CHECK(GasPulseSample(&state, 734, 300, 50));
        CHECK(!GasPulseSample(&state, 1442, 300, 50));
        CHECK(!GasPulseSample(&state, 604, 300, 50));
        CHECK(state.armed);
        CHECK(GasPulseSample(&state, 960, 300, 50));
    }

    {
        GasPulseState state = {4095, 0};
        CHECK(!GasPulseSample(&state, 550, 300, 50));
        CHECK(GasPulseSample(&state, 900, 300, 50));
        CHECK(!GasPulseSample(&state, 1200, 300, 50));
        CHECK(!GasPulseSample(&state, 1100, 300, 50));
        CHECK(!GasPulseSample(&state, 1150, 300, 50));
        CHECK(!state.armed);
        CHECK(!GasPulseSample(&state, 899, 300, 50));
        CHECK(state.armed);
        CHECK(!GasPulseSample(&state, 950, 300, 50));
        CHECK(GasPulseSample(&state, 1202, 300, 50));
    }

    {
        GasPulseState state = {4095, 0};
        CHECK(!GasPulseSample(&state, 550, 300, 50));
        CHECK(!GasPulseSample(&state, 851, 300, 50));
        CHECK(GasPulseSample(&state, 853, 300, 50));
        CHECK(!GasPulseSample(&state, 700, 400, 50));
        CHECK(!state.armed);
        CHECK(!GasPulseSample(&state, 700, 100, 50));
        CHECK(state.armed);
        CHECK(GasPulseSample(&state, 802, 100, 50));
    }

    {
        GasPulseState state = {4095, 0};
        CHECK(!GasPulseSample(&state, 500, 400, 50));
        CHECK(GasPulseSample(&state, 917, 400, 50));
        CHECK(!GasPulseSample(&state, 852, 400, 50));
        CHECK(!GasPulseSample(&state, 1500, 400, 50));
        CHECK(!GasPulseSample(&state, 1100, 400, 50));
        CHECK(!state.armed);
        CHECK(!GasPulseSample(&state, 1099, 400, 50));
        CHECK(GasPulseSample(&state, 1501, 400, 50));
    }

    CHECK(ThresholdStepForHold(0) == 0);
    CHECK(ThresholdStepForHold(1) == 1);
    CHECK(ThresholdStepForHold(9) == 1);
    CHECK(ThresholdStepForHold(10) == 10);
    CHECK(ThresholdStepForHold(29) == 10);
    CHECK(ThresholdStepForHold(30) == 50);
    CHECK(ThresholdStepForHold(100) == 50);

    CHECK(ThresholdClamp(0, 20, 2000) == 20);
    CHECK(ThresholdClamp(100, 20, 2000) == 100);
    CHECK(ThresholdClamp(3000, 20, 2000) == 2000);

    {
        ThresholdKeyState state = {0};
        int i;
        ThresholdKeyStart(&state, THRESHOLD_KEY_P);
        CHECK(ThresholdKeyRelease(&state) == 1);
        CHECK(state.active == 0);

        ThresholdKeyStart(&state, THRESHOLD_KEY_N);
        CHECK(ThresholdKeyRelease(&state) == -1);

        ThresholdKeyStart(&state, THRESHOLD_KEY_P);
        CHECK(ThresholdKeyHold(&state) == 1);
        CHECK(ThresholdKeyRelease(&state) == 0);
        CHECK(state.active == 0);

        ThresholdKeyStart(&state, THRESHOLD_KEY_N);
        CHECK(ThresholdKeyHold(&state) == 1);
        CHECK(ThresholdKeyRelease(&state) == 0);

        ThresholdKeyStart(&state, THRESHOLD_KEY_N);
        for (i = 0; i < 9; i++) CHECK(ThresholdKeyHold(&state) == 1);
        CHECK(ThresholdKeyHold(&state) == 10);
        CHECK(ThresholdKeyRelease(&state) == 0);
    }

    if (failures) return 1;
    puts("Counter and threshold policy checks passed");
    return 0;
}
