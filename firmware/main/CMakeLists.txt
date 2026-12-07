idf_component_register(
    SRCS
        "main.cpp"
        "diagnostics/ErrorJournal.cpp"
        "diagnostics/EspError.cpp"
        "sensor/Icm20948.cpp"
        "storage/NvsNamespace.cpp"
        "storage/NvsStorage.cpp"
    PRIV_INCLUDE_DIRS "."
    PRIV_REQUIRES esp_driver_i2c esp_timer esp_app_format esp_hw_support nvs_flash xtensa
)
