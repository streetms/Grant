#include "sensor/Icm20948.h"

#include <array>
#include <cstdint>

#include "diagnostics/FirmwareErrors.h"
#include "sensor/Icm20948Registers.h"
#include <esp_err.h>
#include <esp_log.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

namespace {

constexpr auto tag = "ICM20948";

constexpr std::uint8_t icm20948Id = 0xEA;
constexpr std::array<std::uint8_t, 2> sensorAddresses{0x69, 0x68};

} // namespace

Icm20948::Icm20948(const I2cBus& bus) noexcept(false) try
    : device_(findSensor(bus)), registers_(device_, whoAmIRegister.bank)
{
    startAccelerometer();
} catch (const EspError& error) {
    throw SensorError{error};
}

void Icm20948::startAccelerometer() const noexcept(false) {
    registers_.write(powerManagement1, 0x80, "Reset sensor");
    vTaskDelay(pdMS_TO_TICKS(100));

    registers_.write(powerManagement1, 0x01, "Wake sensor");
    registers_.write(powerManagement2, 0x07, "Enable only accelerometer");
    vTaskDelay(pdMS_TO_TICKS(100));
}

AccelerationRaw Icm20948::readAcceleration() const noexcept(false)
{
    try {
        return registers_.read<AccelerationRaw>(accelXHigh, "Read acceleration");
    } catch (const EspError& error) {
        throw SensorError{error};
    }
}

I2cDevice Icm20948::findSensor(const I2cBus& bus) noexcept(false)
{
    for (const auto address : sensorAddresses) {
        if (!bus.probe(address, Registers::timeoutMs)) {
            ESP_LOGI(tag, "No I2C response at 0x%02X", address);
            continue;
        }

        auto device = bus.addDevice(address, 100'000);
        const Registers registers{device};
        try {
            const auto id = registers.read<std::uint8_t>(whoAmIRegister, "Read WHO_AM_I");
            ESP_LOGI(tag, "I2C address 0x%02X, WHO_AM_I=0x%02X",
                     static_cast<unsigned>(address), static_cast<unsigned>(id));
            if (id == icm20948Id) {
                return device;
            }
        } catch (const EspError& error) {
            ESP_LOGW(tag, "%s at 0x%02X failed: %s", error.what(),
                     static_cast<unsigned>(address), esp_err_to_name(error.code()));
        }
    }

    throw EspError{ESP_ERR_NOT_FOUND, "Find ICM-20948"};
}
