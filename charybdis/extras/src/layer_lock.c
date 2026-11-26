/* &lk <layer>: lock a layer on; one lock at a time. */

#define DT_DRV_COMPAT zmk_behavior_layer_lock

#include <zephyr/device.h>
#include <drivers/behavior.h>
#include <zephyr/logging/log.h>

#include <zmk/behavior.h>
#include <zmk/keymap.h>
#include <zmk/event_manager.h>
#include <zmk/events/layer_state_changed.h>

#include "../../config/layers.h"

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#define NO_LOCK -1

static int locked_layer = NO_LOCK;
/* The locked layer is switched off while another content layer is held; held_layer is that one. */
static bool suspended;
static int held_layer = NO_LOCK;

static bool is_content(int l) { return l == NAV || l == SYM || l == MEDIA; }

static int lk_pressed(struct zmk_behavior_binding *binding,
                      struct zmk_behavior_binding_event event) {
    int layer = binding->param1;

    suspended = false;

    if (layer == locked_layer) {
        locked_layer = NO_LOCK; /* clear first so the listener doesn't re-activate it */
        return zmk_keymap_layer_deactivate(layer);
    }

    int old = locked_layer;
    locked_layer = layer;
    if (old != NO_LOCK) {
        zmk_keymap_layer_deactivate(old);
    }
    return zmk_keymap_layer_activate(layer);
}

static int lk_released(struct zmk_behavior_binding *binding,
                       struct zmk_behavior_binding_event event) {
    return ZMK_BEHAVIOR_OPAQUE;
}

static int lk_layer_changed(const zmk_event_t *eh) {
    const struct zmk_layer_state_changed *ev = as_zmk_layer_state_changed(eh);

    if (!ev || locked_layer == NO_LOCK) {
        return ZMK_EV_EVENT_BUBBLE;
    }

    if (ev->state && !suspended && ev->layer != locked_layer && is_content(ev->layer) &&
        zmk_keymap_layer_active(locked_layer)) {
        /* another content layer is being held: let it through; flag first, our deactivate re-enters */
        suspended = true;
        held_layer = ev->layer;
        zmk_keymap_layer_deactivate(locked_layer);
    } else if (!ev->state && suspended && ev->layer == held_layer) {
        suspended = false;
        held_layer = NO_LOCK;
        zmk_keymap_layer_activate(locked_layer);
    } else if (!ev->state && !suspended && ev->layer == locked_layer) {
        zmk_keymap_layer_activate(locked_layer);
    }
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(layer_lock, lk_layer_changed);
ZMK_SUBSCRIPTION(layer_lock, zmk_layer_state_changed);

#if IS_ENABLED(CONFIG_ZMK_BEHAVIOR_METADATA)
static const struct behavior_parameter_value_metadata param_values[] = {
    {
        .display_name = "Layer",
        .type = BEHAVIOR_PARAMETER_VALUE_TYPE_LAYER_ID,
    },
};

static const struct behavior_parameter_metadata_set param_metadata_set[] = {{
    .param1_values = param_values,
    .param1_values_len = ARRAY_SIZE(param_values),
}};

static const struct behavior_parameter_metadata metadata = {
    .sets_len = ARRAY_SIZE(param_metadata_set),
    .sets = param_metadata_set,
};
#endif

static const struct behavior_driver_api lk_driver_api = {
    .binding_pressed = lk_pressed,
    .binding_released = lk_released,
#if IS_ENABLED(CONFIG_ZMK_BEHAVIOR_METADATA)
    .parameter_metadata = &metadata,
#endif
};

BEHAVIOR_DT_INST_DEFINE(0, NULL, NULL, NULL, NULL, POST_KERNEL, CONFIG_KERNEL_INIT_PRIORITY_DEFAULT,
                        &lk_driver_api);
