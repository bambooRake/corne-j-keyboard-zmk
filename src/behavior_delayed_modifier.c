/* Delayed modifier releases, kept independent of the global macro queue. */
#define DT_DRV_COMPAT zmk_behavior_corne_delayed_modifier

#include <errno.h>
#include <zephyr/device.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/util.h>
#include <drivers/behavior.h>
#include <zmk/behavior.h>
#include <zmk/events/keycode_state_changed.h>

#define MAX_POSITIONS 64
#define RELEASE_DELAY_MS 180

struct delayed_slot {
    struct k_work_delayable work;
    uint32_t keycode;
    bool active;
    bool held;
    int64_t release_at;
};

static struct delayed_slot slots[MAX_POSITIONS];
K_MUTEX_DEFINE(slots_mutex);

static void release_work(struct k_work *work) {
    struct delayed_slot *slot = CONTAINER_OF(k_work_delayable_from_work(work),
                                              struct delayed_slot, work);
    k_mutex_lock(&slots_mutex, K_FOREVER);
    int64_t remaining = slot->release_at - k_uptime_get();
    if (slot->active && !slot->held && remaining > 0) {
        k_work_reschedule(&slot->work, K_MSEC(remaining));
    } else if (slot->active && !slot->held) {
        raise_zmk_keycode_state_changed_from_encoded(slot->keycode, false, k_uptime_get());
        slot->active = false;
    }
    k_mutex_unlock(&slots_mutex);
}

static int delayed_press(struct zmk_behavior_binding *binding,
                         struct zmk_behavior_binding_event event) {
    if (event.position >= MAX_POSITIONS) {
        return -EINVAL;
    }
    struct delayed_slot *slot = &slots[event.position];
    k_mutex_lock(&slots_mutex, K_FOREVER);
    k_work_cancel_delayable(&slot->work);
    slot->held = true;
    if (slot->active && slot->keycode != binding->param1) {
        raise_zmk_keycode_state_changed_from_encoded(slot->keycode, false, event.timestamp);
        slot->active = false;
    }
    if (!slot->active) {
        slot->keycode = binding->param1;
        slot->active = true;
        raise_zmk_keycode_state_changed_from_encoded(slot->keycode, true, event.timestamp);
    }
    k_mutex_unlock(&slots_mutex);
    return ZMK_BEHAVIOR_OPAQUE;
}

static int delayed_release(struct zmk_behavior_binding *binding,
                           struct zmk_behavior_binding_event event) {
    ARG_UNUSED(binding);
    if (event.position >= MAX_POSITIONS) {
        return -EINVAL;
    }
    k_mutex_lock(&slots_mutex, K_FOREVER);
    if (slots[event.position].active) {
        slots[event.position].held = false;
        slots[event.position].release_at = k_uptime_get() + RELEASE_DELAY_MS;
        k_work_reschedule(&slots[event.position].work, K_MSEC(RELEASE_DELAY_MS));
    }
    k_mutex_unlock(&slots_mutex);
    return ZMK_BEHAVIOR_OPAQUE;
}

static int delayed_init(const struct device *dev) {
    ARG_UNUSED(dev);
    for (size_t i = 0; i < ARRAY_SIZE(slots); i++) {
        k_work_init_delayable(&slots[i].work, release_work);
    }
    return 0;
}

#if IS_ENABLED(CONFIG_ZMK_BEHAVIOR_METADATA)
static const struct behavior_parameter_value_metadata delayed_values[] = {
    { .display_name = "Modifier", .type = BEHAVIOR_PARAMETER_VALUE_TYPE_HID_USAGE },
};
static const struct behavior_parameter_metadata_set delayed_sets[] = {{
    .param1_values = delayed_values,
    .param1_values_len = ARRAY_SIZE(delayed_values),
}};
static const struct behavior_parameter_metadata delayed_metadata = {
    .sets_len = ARRAY_SIZE(delayed_sets),
    .sets = delayed_sets,
};
#endif

static const struct behavior_driver_api delayed_api = {
    .binding_pressed = delayed_press,
    .binding_released = delayed_release,
#if IS_ENABLED(CONFIG_ZMK_BEHAVIOR_METADATA)
    .parameter_metadata = &delayed_metadata,
#endif
};

#define DELAYED_INST(n) \
    BEHAVIOR_DT_INST_DEFINE(n, delayed_init, NULL, NULL, NULL, POST_KERNEL, \
                            CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &delayed_api);
DT_INST_FOREACH_STATUS_OKAY(DELAYED_INST)
