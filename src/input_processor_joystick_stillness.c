#include <zephyr/device.h>
#include <zephyr/input/input.h>
#include <zephyr/kernel.h>
#include <drivers/input_processor.h>
#include "joystick_stillness.h"

static int axis_for_event(const struct input_event *event) {
    if (event->type != INPUT_EV_REL) return -1;
    if (event->code == INPUT_REL_X) return 0;
    if (event->code == INPUT_REL_Y) return 1;
    return -1;
}

#define DT_DRV_COMPAT zmk_input_processor_corne_stillness
static int filter_stillness(const struct device *dev, struct input_event *event,
                            uint32_t param1, uint32_t param2,
                            struct zmk_input_processor_state *state) {
    ARG_UNUSED(param1); ARG_UNUSED(param2); ARG_UNUSED(state);
    int axis = axis_for_event(event);
    if (axis >= 0) {
        event->value = corne_stillness_filter(dev->data, (unsigned int)axis,
                                              event->value, k_uptime_get());
        event->value = corne_cursor_deadzone((unsigned int)axis, event->value);
    }
    return ZMK_INPUT_PROC_CONTINUE;
}
static const struct zmk_input_processor_driver_api stillness_api = {
    .handle_event = filter_stillness,
};
#define STILLNESS_INST(n) \
    static struct corne_joystick_stillness stillness_data_##n; \
    DEVICE_DT_INST_DEFINE(n, NULL, NULL, &stillness_data_##n, NULL, POST_KERNEL, \
                          CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &stillness_api);
DT_INST_FOREACH_STATUS_OKAY(STILLNESS_INST)
#undef DT_DRV_COMPAT

#define DT_DRV_COMPAT zmk_input_processor_corne_scroll_deadzone
static int filter_scroll(const struct device *dev, struct input_event *event,
                         uint32_t param1, uint32_t param2,
                         struct zmk_input_processor_state *state) {
    ARG_UNUSED(dev); ARG_UNUSED(param1); ARG_UNUSED(param2); ARG_UNUSED(state);
    int axis = axis_for_event(event);
    if (axis >= 0) event->value = corne_scroll_deadzone((unsigned int)axis, event->value);
    return ZMK_INPUT_PROC_CONTINUE;
}
static const struct zmk_input_processor_driver_api scroll_api = {
    .handle_event = filter_scroll,
};
#define SCROLL_INST(n) \
    DEVICE_DT_INST_DEFINE(n, NULL, NULL, NULL, NULL, POST_KERNEL, \
                          CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &scroll_api);
DT_INST_FOREACH_STATUS_OKAY(SCROLL_INST)
