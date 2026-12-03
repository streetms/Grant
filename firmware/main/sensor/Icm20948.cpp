#include "Icm20948.h"

#include <array>
#include <cstdint>

#include "Icm20948Registers.h"
#include "diagnostics/EspError.h"
#include "esp_err.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace {

constexpr auto tag = "ICM20948";

// ICM-20948 user bank 0 registers.
constexpr std::uint8_t whoAmIRegister = 0x00;
constexpr std::uint8_t powerManagement1 = 0x06;
constexpr std::uint8_t powerManagement2 = 0x07;
constexpr std::uint8_t accelXHigh = 0x2D;
constexpr std::uint8_t registerBank = 0x7F;
constexpr std::uint8_t icm20948Id = 0xEA;
constexpr std::array<std::uint8_t, 2> sensorAddresses{0x69, 0x68};

} // namespace

Icm20948::Icm20948(const I2cBus& bus)
    : device_(findSensor(bus)), registers_(device_)
{
    startAccelerometer();
}

void Icm20948::startAccelerometer()
{
    throwIfError(registers_.write(powerManagement1, 0x80), "Reset sensor");
    vTaskDelay(pdMS_TO_TICKS(100));

    throwIfError(registers_.write(powerManagement1, 0x01), "Wake sensor");
    throwIfError(registers_.write(powerManagement2, 0x07), "Enable only accelerometer");
    vTaskDelay(pdMS_TO_TICKS(100));
}

std::optional<AccelerationRaw> Icm20948::readAcceleration() const
{
    return registers_.read<AccelerationRaw>(accelXHigh);
}

I2cDevice Icm20948::findSensor(const I2cBus& bus)
{
    for (const auto address : sensorAddresses) {
        if (!bus.probe(address, Registers::timeoutMs)) {
            ESP_LOGI(tag, "No I2C response at 0x%02X", address);
            continue;
        }

        auto device = bus.addDevice(address, 100'000);
        const Registers registers{device};
        const auto selectBank = registers.write(registerBank, 0);
        if (selectBank != ESP_OK) {
            ESP_LOGW(tag, "Register bank selection at 0x%02X failed: %s",
                     static_cast<unsigned>(address), esp_err_to_name(selectBank));
        } else if (const auto id = registers.read<std::uint8_t>(whoAmIRegister)) {
            ESP_LOGI(tag, "I2C address 0x%02X, WHO_AM_I=0x%02X",
                     static_cast<unsigned>(address), static_cast<unsigned>(*id));
            if (*id == icm20948Id) {
                return device;
            }
        }
    }

    throw EspError{ESP_ERR_NOT_FOUND, "Find ICM-20948"};
}
