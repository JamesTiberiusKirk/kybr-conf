/* Peripheral side of activity_sync.c: a press injects a dummy input event, which
 * zmk/app/src/activity.c (INPUT_CALLBACK_DEFINE(NULL, ...)) counts as activity. */

#define DT_DRV_COMPAT zmk_behavior_wake

#include <zephyr/device.h>
#include <zephyr/input/input.h>
#include <drivers/behavior.h>

#include <zmk/behavior.h>

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

static int wake_pressed(struct zmk_behavior_binding *binding,
                        struct zmk_behavior_binding_event event) {
    /* NULL dev: only device-agnostic listeners (activity.c) see it. Runs in BT RX, so no wait. */
    input_report(NULL, INPUT_EV_MSC, 0, 0, true, K_NO_WAIT);
    return ZMK_BEHAVIOR_OPAQUE;
}

static int wake_released(struct zmk_behavior_binding *binding,
                         struct zmk_behavior_binding_event event) {
    return ZMK_BEHAVIOR_OPAQUE;
}

static const struct behavior_driver_api wake_api = {
    .binding_pressed = wake_pressed,
    .binding_released = wake_released,
#if IS_ENABLED(CONFIG_ZMK_BEHAVIOR_METADATA)
    .get_parameter_metadata = zmk_behavior_get_empty_param_metadata,
#endif
};

BEHAVIOR_DT_INST_DEFINE(0, NULL, NULL, NULL, NULL, POST_KERNEL,
                        CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &wake_api);

#endif
