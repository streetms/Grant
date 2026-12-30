#include <cinttypes>
#include <cstdio>
#include "ble/GrantBleService.h"
#include "board/Esp32Board.h"
#include "diagnostics/ErrorJournal.h"
#include "diagnostics/FirmwareErrors.h"
#include "sensor/Icm20948.h"
#include "storage/NvsStorage.h"
#include <esp_err.h>
#include <esp_log.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

namespace {

constexpr auto tag = "ICM20948";

} // namespace

extern "C" void app_main()
{
    try {
        NvsStorage::initialize();

        try {
            GrantBleService::start();
            Esp32Board board;
            Icm20948 sensor{board.i2cBus()};

            std::puts("read_time_us,x_raw,y_raw,z_raw");
            auto lastWakeTime = xTaskGetTickCount();
            for (;;) {
                const auto timeUs = esp_timer_get_time();
                const auto sample = sensor.readAcceleration();
                GrantBleService::notifySample({static_cast<std::uint32_t>(timeUs), sample.x, sample.y, sample.z});
                std::printf("time=%" PRId64 ",X=%d;Y=%d;Z=%d\n", timeUs, sample.x, sample.y, sample.z);
                vTaskDelayUntil(&lastWakeTime, pdMS_TO_TICKS(100));
            }
        } catch (const FirmwareError& error) {
            ESP_LOGE(tag, "%s: %" PRId32, error.what(), error.code());
            ErrorJournal::save(error);
        }
    } catch (const NvsError& error) {
        ESP_LOGE("NVS", "%s: %s", error.what(), esp_err_to_name(error.code()));
    }
}
