idf_component_register(
    SRCS
        "main.cpp"
        "sensor/Icm20948.cpp"
    PRIV_INCLUDE_DIRS "."
    PRIV_REQUIRES esp_driver_i2c esp_timer
)
