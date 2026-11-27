/* &bootloader that first paints this half's LEDs red. The bootloader doesn't drive
 * the LEDs, so WS2812s keep showing the last frame: red = "this half is in boot mode".
 * ponytail: relies on LED power/data surviving the reset; hardware-verify. */

#define DT_DRV_COMPAT zmk_behavior_boot_red

#include <zephyr/device.h>
#include <zephyr/drivers/led_strip.h>
#include <drivers/behavior.h>
#include <dt-bindings/zmk/reset.h>

#include <hal/nrf_power.h>
#include <cmsis_core.h>

#include <zmk/behavior.h>

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

#define STRIP DT_NODELABEL(led_strip)
#define LEDS DT_PROP(STRIP, chain_length)
#define RED {.r = 0x60, .g = 0, .b = 0} /* not full: keeps the draw down while it sits there */

struct k_work_q *kp_rgb_work_q(void); /* zmk-rgb-matrix/src/rgb_workqueue.c */

static int boot_red_pressed(struct zmk_behavior_binding *binding,
                            struct zmk_behavior_binding_event event) {
    static struct led_rgb px[LEDS];
    for (size_t i = 0; i < LEDS; i++) {
        px[i] = (struct led_rgb)RED;
    }
    /* Stop rgb-matrix rendering (finish the current frame, refuse new ones) so it
     * can't overwrite the red before the reboot. */
    k_work_queue_drain(kp_rgb_work_q(), true);
    led_strip_update_rgb(DEVICE_DT_GET(STRIP), px, LEDS);
    /* Write the Adafruit UF2 magic straight into GPREGRET and reset: exactly what ZMK v0.3
     * (Zephyr 3.5, NRF_STORE_REBOOT_TYPE_GPREGRET) did for &bootloader. On Zephyr 4.1 neither
     * sys_reboot(RST_UF2) nor bootmode_set() + warm reboot kept these clone boards in the
     * bootloader (hardware-observed 2026-11-27). */
    nrf_power_gpregret_set(NRF_POWER, 0, RST_UF2);
    NVIC_SystemReset();
    return ZMK_BEHAVIOR_OPAQUE;
}

static const struct behavior_driver_api boot_red_api = {
    .binding_pressed = boot_red_pressed,
    .locality = BEHAVIOR_LOCALITY_EVENT_SOURCE, /* reboot the half the key is on */
#if IS_ENABLED(CONFIG_ZMK_BEHAVIOR_METADATA)
    .get_parameter_metadata = zmk_behavior_get_empty_param_metadata,
#endif
};

BEHAVIOR_DT_INST_DEFINE(0, NULL, NULL, NULL, NULL, POST_KERNEL,
                        CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &boot_red_api);

#endif
