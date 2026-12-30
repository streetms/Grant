idf_component_register(
    SRCS
        "src/main.cpp"
        "src/ble/GattAccessContext.cpp"
        "src/ble/GrantBleAuth.cpp"
        "src/ble/GrantBleService.cpp"
        "src/ble/MbufView.cpp"
        "src/ble/NimbleEventQueue.cpp"
        "src/crypto/HmacSha256Key.cpp"
        "src/diagnostics/ErrorJournal.cpp"
        "src/diagnostics/FirmwareError.cpp"
        "src/sensor/Icm20948.cpp"
        "src/storage/NvsNamespace.cpp"
        "src/storage/NvsStorage.cpp"
    PRIV_INCLUDE_DIRS "include" "../../common"
    PRIV_REQUIRES bt esp_driver_i2c esp_driver_uart esp_timer esp_app_format esp_hw_support mbedtls nvs_flash xtensa
)

include(FetchContent)
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()
FetchContent_Declare(etl
    URL https://codeload.github.com/ETLCPP/etl/tar.gz/refs/tags/20.50.1
    URL_HASH SHA256=4e258a0203093bc4728d959d3f7543d65d97dcdf5c435e5c215fb8534be00fd9
)
FetchContent_MakeAvailable(etl)
target_link_libraries(${COMPONENT_LIB} PRIVATE etl::etl)
