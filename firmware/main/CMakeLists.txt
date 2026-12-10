idf_component_register(
    SRCS
        "src/main.cpp"
        "src/diagnostics/ErrorJournal.cpp"
        "src/diagnostics/FirmwareError.cpp"
        "src/sensor/Icm20948.cpp"
        "src/storage/NvsNamespace.cpp"
        "src/storage/NvsStorage.cpp"
    PRIV_INCLUDE_DIRS "include"
    PRIV_REQUIRES esp_driver_i2c esp_timer esp_app_format esp_hw_support nvs_flash xtensa
)
