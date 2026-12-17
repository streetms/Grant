idf_component_register(
    SRCS
        "src/main.cpp"
        "src/ble/GattAccessContext.cpp"
        "src/ble/GrantBleAuth.cpp"
        "src/ble/GrantBleService.cpp"
        "src/ble/MbufView.cpp"
        "src/crypto/HmacSha256Key.cpp"
        "src/diagnostics/ErrorJournal.cpp"
        "src/diagnostics/FirmwareError.cpp"
        "src/sensor/Icm20948.cpp"
        "src/storage/NvsNamespace.cpp"
        "src/storage/NvsStorage.cpp"
    PRIV_INCLUDE_DIRS "include" "../../common"
    PRIV_REQUIRES bt esp_driver_i2c esp_driver_uart esp_timer esp_app_format esp_hw_support mbedtls nvs_flash xtensa
)
