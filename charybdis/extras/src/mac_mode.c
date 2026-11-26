/* Mac mode: layer MAC is on iff output is BLE and the active BLE profile is MAC_PROFILE. */

#include <zephyr/kernel.h>

#include <zmk/ble.h>
#include <zmk/endpoints.h>
#include <zmk/keymap.h>
#include <zmk/event_manager.h>
#include <zmk/events/ble_active_profile_changed.h>
#include <zmk/events/endpoint_changed.h>

#include "../../config/layers.h"

#define MAC_PROFILE 4 /* BT_SEL 4 */

static int mac_mode_update(const zmk_event_t *eh) {
    bool mac = zmk_endpoint_get_selected().transport == ZMK_TRANSPORT_BLE &&
               zmk_ble_active_profile_index() == MAC_PROFILE;

    if (mac && !zmk_keymap_layer_active(MAC)) {
        zmk_keymap_layer_activate(MAC, false);
    } else if (!mac && zmk_keymap_layer_active(MAC)) {
        zmk_keymap_layer_deactivate(MAC, false);
    }
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(mac_mode, mac_mode_update);
ZMK_SUBSCRIPTION(mac_mode, zmk_ble_active_profile_changed);
ZMK_SUBSCRIPTION(mac_mode, zmk_endpoint_changed);
