#ifndef GAS_PULSE_POLICY_H
#define GAS_PULSE_POLICY_H

#include <stdint.h>

typedef struct
{
    /* Baseline while armed; peak since the last count otherwise. */
    uint16_t reference;
    uint8_t armed;
} GasPulseState;

static inline uint8_t GasPulseSample(GasPulseState *state, uint16_t sample,
                                   uint16_t threshold, uint16_t min_threshold)
{
    if(state->armed)
    {
        if((uint32_t)state->reference > (uint32_t)sample + min_threshold)
        {
            state->reference = sample;
        }
    }
    else if(sample > state->reference)
    {
        state->reference = sample;
    }
    else if((uint32_t)state->reference > (uint32_t)sample + threshold)
    {
        state->reference = sample;
        state->armed = 1;
    }

    if(state->armed &&
       (uint32_t)sample > (uint32_t)state->reference + threshold)
    {
        state->reference = sample;
        state->armed = 0;
        return 1;
    }

    if(state->armed && state->reference < 4095)
    {
        state->reference++;
    }
    return 0;
}

#endif
