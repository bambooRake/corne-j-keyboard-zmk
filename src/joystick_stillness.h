#pragma once
#include <stdbool.h>
#include <stdint.h>

/* Input units are 10 mV after the right side's fixed deadzone. */
#define CORNE_STILLNESS_LIMIT 25
#define CORNE_STILLNESS_TOLERANCE 3
#define CORNE_STILLNESS_DELAY_MS 300
#define CORNE_STILLNESS_SAMPLE_GAP_MS 250

struct corne_joystick_axis {
    int32_t reference;
    int64_t last_event_ms;
    bool seen;
    bool suppressed;
};
struct corne_joystick_stillness {
    struct corne_joystick_axis axis[2];
    int64_t last_change_ms;
};

static inline int32_t corne_stillness_filter(struct corne_joystick_stillness *state,
                                             unsigned int axis, int32_t value,
                                             int64_t now_ms) {
    struct corne_joystick_axis *a = &state->axis[axis];
    int64_t magnitude = value < 0 ? -(int64_t)value : value;
    int64_t difference = (int64_t)value - a->reference;
    if (difference < 0) difference = -difference;
    if (!a->seen || now_ms - a->last_event_ms > CORNE_STILLNESS_SAMPLE_GAP_MS ||
        magnitude > CORNE_STILLNESS_LIMIT || difference > CORNE_STILLNESS_TOLERANCE) {
        a->reference = value;
        a->seen = true;
        a->suppressed = false;
        state->last_change_ms = now_ms;
    }
    a->last_event_ms = now_ms;
    if (magnitude <= CORNE_STILLNESS_LIMIT &&
        (a->suppressed || now_ms - state->last_change_ms >= CORNE_STILLNESS_DELAY_MS)) {
        a->suppressed = true;
        return 0;
    }
    return value;
}

static inline int32_t corne_cursor_deadzone(unsigned int axis, int32_t value) {
    /* Input already excludes 10mV on the right. Each unit represents 10mV.
     * X+: right 180mV, X-: left 60mV, Y-: up 120mV, Y+: down 60mV. */
    const int32_t positive = axis == 0 ? 17 : 5;
    const int32_t negative = axis == 0 ? 5 : 11;
    if (value > positive) return value - positive;
    if (value < -negative) return value + negative;
    return 0;
}

static inline int32_t corne_scroll_deadzone(unsigned int axis, int32_t value) {
    /* Reproduce approximately X=210mV / Y=145mV with the right side at 10mV. */
    const int32_t threshold = axis == 0 ? 20 : 14;
    if (value > threshold) return value - threshold;
    if (value < -threshold) return value + threshold;
    return 0;
}
