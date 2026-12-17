#include <zephyr/kernel.h>
#include <zephyr/fatal.h>
#include <zephyr/sys/reboot.h>

/* Zephyr's default handler halts forever on any fatal error (BT controller assert, fault),
 * which leaves a half dead until it is reset by hand. Reset instead. SYS_REBOOT_COLD is a
 * plain NVIC_SystemReset: GPREGRET is not touched, so this is a normal boot, never the UF2
 * bootloader (that needs the RST_UF2 magic written by behavior_boot_red.c). */
void k_sys_fatal_error_handler(unsigned int reason, const struct arch_esf *esf) {
    ARG_UNUSED(reason);
    ARG_UNUSED(esf);
    sys_reboot(SYS_REBOOT_COLD);
}
