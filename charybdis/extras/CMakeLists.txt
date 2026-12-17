zephyr_library()

# Keymap/behaviors only exist on the central (right half).
zephyr_library_sources_ifdef(CONFIG_ZMK_SPLIT_ROLE_CENTRAL src/mac_mode.c)
# Activity sync: central pings the left, the left's &wake behavior counts it as activity.
zephyr_library_sources_ifdef(CONFIG_ZMK_SPLIT_ROLE_CENTRAL src/activity_sync.c)
zephyr_library_sources(src/behavior_wake.c)
zephyr_library_sources(src/behavior_boot_red.c)
# BT name follows CONFIG_ZMK_KEYBOARD_NAME even when an older name is saved in settings.
zephyr_library_sources_ifdef(CONFIG_ZMK_SPLIT_ROLE_CENTRAL src/name_sync.c)
# Fatal errors reset the half instead of halting it.
zephyr_library_sources(src/fatal_reboot.c)
