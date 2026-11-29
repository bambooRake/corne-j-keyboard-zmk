#pragma once
#include <stdint.h>
#include <limits.h>

/* Driver output is approximately 20 at full deflection after its deadzone.
 * Keep the existing curve through 15 (about 75%), then add a quadratic
 * boost reaching twice the previous full-deflection output at 20.
 * Carry fractions between reports so small movements are not discarded. */
static inline int32_t corne_joystick_curve(int32_t value, int16_t *remainder) {
    const int64_t denominator = 4000;
    int64_t magnitude = value < 0 ? -(int64_t)value : value;
    int64_t limited = magnitude < 20 ? magnitude : 20;
    int64_t boost = limited > 15 ? limited - 15 : 0;
    int64_t numerator = (int64_t)value *
                        (1600 + 11 * limited * limited + 240 * boost * boost);
    if (remainder) {
        if ((value > 0 && *remainder < 0) || (value < 0 && *remainder > 0)) {
            *remainder = 0;
        }
        numerator += *remainder;
    }
    int64_t result = numerator / denominator;
    if (result > INT16_MAX || result < -INT16_MAX) {
        if (remainder) *remainder = 0;
        return result > 0 ? INT16_MAX : -INT16_MAX;
    }
    if (remainder) *remainder = (int16_t)(numerator - result * denominator);
    return (int32_t)result;
}
