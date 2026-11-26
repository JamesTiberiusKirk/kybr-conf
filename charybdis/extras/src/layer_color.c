/* Whole-board solid colour follows the topmost content layer. Central only; the left half is
 * driven by invoking &rgb_ug (global locality) so ZMK forwards it over the split link.
 *
 * Runs from delayable work items (never inside the layer event). RGB_COLOR_HSB does not persist
 * anything; RGB_EFS does (settings save), so on layer changes the solid-effect command is sent
 * only on boot and when the central's own effect is not solid.
 * ZMK v0.3 raises no event on the central when a peripheral connects, so a bt_conn callback
 * triggers a full state sync (on/off, solid, colour+brightness) straight to the peripheral. */

#include <zephyr/kernel.h>
#include <dt-bindings/zmk/rgb.h>

#include <zephyr/bluetooth/conn.h>

#include <drivers/ext_power.h>
#include <zmk/activity.h>
#include <zmk/behavior.h>
#include <zmk/split/central.h>
#include <zmk/keymap.h>
#include <zmk/rgb_underglow.h>
#include <zmk/event_manager.h>
#include <zmk/events/layer_state_changed.h>

#include "../../config/layers.h"

/* Hue/saturation per layer; brightness is left as the user set it. */
static const struct {
    uint16_t h;
    uint8_t s;
} colors[] = {
    [BASE] = {220, 100},  /* blue */
    [NAV] = {170, 100},   /* teal */
    [SYM] = {120, 100},   /* green */
    [MEDIA] = {275, 100}, /* purple */
};

#define BOOT_DELAY_S 5
#define SYNC_DELAY_S 2 /* GATT discovery on the new link must finish before behavior invokes work */
#define SYNC_REPEAT 2  /* send twice, 4 s apart, in case the first lands too early */

static struct k_work_delayable color_work;
static struct k_work_delayable sync_work;
static int sync_left;
static int shown = -1;

static void rgb_send(uint32_t cmd, uint32_t param2) {
    struct zmk_behavior_binding b = {.behavior_dev = "rgb_ug", .param1 = cmd, .param2 = param2};
    struct zmk_behavior_binding_event ev = {.timestamp = k_uptime_get()};

    zmk_behavior_invoke_binding(&b, ev, true);
}

static int current_layer(void) {
    /* MAC / MAC_NAV are modifiers of Base / Nav, not content layers: skip them. */
    for (int l = MEDIA; l > BASE; l--) {
        if (l == MAC || l == MAC_NAV || !zmk_keymap_layer_active(l)) {
            continue;
        }
        return l;
    }
    return BASE;
}

static uint32_t current_hsb(int layer) {
    return RGB_COLOR_HSB_VAL(colors[layer].h, colors[layer].s, zmk_rgb_underglow_calc_brt(0).b);
}

static void color_work_fn(struct k_work *work) {
    int layer = current_layer();

    if (shown == -1) {
        /* Boot: settings can restore "LEDs off" (ZMK saves the idle auto-off as the user state, and
         * deep-sleep wake is a reboot) or "ext power off". Force both on once; on/off from the
         * RGB_TOG key is therefore not kept across reboots. */
        const struct device *ep = DEVICE_DT_GET_ANY(zmk_ext_power_generic);
        if (ep && device_is_ready(ep)) {
            ext_power_enable(ep);
        }
        zmk_rgb_underglow_on();
    }

    if (shown == -1 || (layer != shown && zmk_rgb_underglow_calc_effect(0) != 0)) {
        rgb_send(RGB_EFS_CMD, 0); /* solid; persists, so not every time */
    }
    shown = layer;
    rgb_send(RGB_COLOR_HSB_CMD, current_hsb(layer));
}

static void peripheral_send(uint32_t cmd, uint32_t param2) {
    struct zmk_behavior_binding b = {.behavior_dev = "rgb_ug", .param1 = cmd, .param2 = param2};
    struct zmk_behavior_binding_event ev = {.timestamp = k_uptime_get()};

    zmk_split_central_invoke_behavior(0, &b, ev, true);
}

static void sync_work_fn(struct k_work *work) {
    bool on = false;

    zmk_rgb_underglow_get_state(&on);
    peripheral_send(RGB_EFS_CMD, 0);
    peripheral_send(RGB_COLOR_HSB_CMD, current_hsb(current_layer()));
    /* During idle auto-off the central reports on=false; sending that would fight the left
     * half's own idle/wake handling (it would stay dark after wake). Only sync on/off when awake. */
    if (zmk_activity_get_state() == ZMK_ACTIVITY_ACTIVE) {
        peripheral_send(on ? RGB_ON_CMD : RGB_OFF_CMD, 0);
    }

    if (--sync_left > 0) {
        k_work_reschedule(&sync_work, K_SECONDS(4));
    }
}

static void peripheral_connected(struct bt_conn *conn, uint8_t err) {
    struct bt_conn_info info;

    /* Only links where we are the BLE central are the split peripheral (the host is the other way). */
    if (err || bt_conn_get_info(conn, &info) || info.role != BT_CONN_ROLE_CENTRAL) {
        return;
    }
    sync_left = SYNC_REPEAT;
    k_work_reschedule(&sync_work, K_SECONDS(SYNC_DELAY_S));
}

BT_CONN_CB_DEFINE(layer_color_conn_cb) = {.connected = peripheral_connected};

static int layer_color_changed(const zmk_event_t *eh) {
    k_work_reschedule(&color_work, K_MSEC(30));
    return ZMK_EV_EVENT_BUBBLE;
}

static int layer_color_init(void) {
    k_work_init_delayable(&color_work, color_work_fn);
    k_work_init_delayable(&sync_work, sync_work_fn);
    k_work_schedule(&color_work, K_SECONDS(BOOT_DELAY_S));
    return 0;
}

SYS_INIT(layer_color_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);

ZMK_LISTENER(layer_color, layer_color_changed);
ZMK_SUBSCRIPTION(layer_color, zmk_layer_state_changed);
