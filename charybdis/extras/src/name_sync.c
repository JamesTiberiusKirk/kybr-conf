/* BT name sync: a name saved in settings (bt/name) overrides CONFIG_ZMK_KEYBOARD_NAME.
 * Rewrite the saved name when it differs from the config, so a rename in charybdis.conf takes effect. */

#include <string.h>

#include <zephyr/kernel.h>
#include <zephyr/init.h>
#include <zephyr/bluetooth/bluetooth.h>

#include <zmk/ble.h>

static char config_name[] = CONFIG_BT_DEVICE_NAME;

static void name_sync_cb(struct k_work *work) {
    if (strcmp(bt_get_name(), config_name) != 0) {
        zmk_ble_set_device_name(config_name);
    }
}

static K_WORK_DELAYABLE_DEFINE(name_sync_work, name_sync_cb);

static int name_sync_init(void) {
    /* ponytail: fixed 2 s after boot (settings are loaded from main() by then) instead of
     * hooking the settings commit order; move to a settings commit handler if this ever races. */
    k_work_schedule(&name_sync_work, K_SECONDS(2));
    return 0;
}

SYS_INIT(name_sync_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);
