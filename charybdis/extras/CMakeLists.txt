zephyr_library()

# Keymap/behaviors only exist on the central (right half).
zephyr_library_sources_ifdef(CONFIG_ZMK_SPLIT_ROLE_CENTRAL src/layer_lock.c src/mac_mode.c src/layer_color.c)
