zephyr_library()

# Keymap/behaviors only exist on the central (right half).
zephyr_library_sources_ifdef(CONFIG_ZMK_SPLIT_ROLE_CENTRAL src/mac_mode.c)
# Activity sync: central pings the left, the left's &wake behavior counts it as activity.
zephyr_library_sources_ifdef(CONFIG_ZMK_SPLIT_ROLE_CENTRAL src/activity_sync.c)
zephyr_library_sources(src/behavior_wake.c)
zephyr_library_sources(src/behavior_boot_red.c)
