idf_component_register(
    SRCS "passport.c" "mount.c" "touch_ring.c" "muse_command.c"
    INCLUDE_DIRS "include"
    PRIV_INCLUDE_DIRS "."
    REQUIRES esp_driver_gpio esp_timer json nvs_flash capabilities_registry
    PRIV_REQUIRES esp_driver_touch_sens log
)
