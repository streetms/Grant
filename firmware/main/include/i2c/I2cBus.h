#pragma once

#include <cstdint>

#include "I2cDevice.h"
#include "diagnostics/FirmwareErrors.h"
#include <driver/i2c_master.h>
#include <esp_err.h>

class I2cBus {
public:
    explicit I2cBus(const i2c_master_bus_config_t& config) noexcept(false)
    {
        throwIfError(i2c_new_master_bus(&config, &handle_), "Initialize I2C bus");
    }

    I2cBus(const I2cBus&) = delete;
    I2cBus& operator=(const I2cBus&) = delete;

    ~I2cBus()
    {
        ESP_ERROR_CHECK_WITHOUT_ABORT(i2c_del_master_bus(handle_));
    }

    [[nodiscard]] bool probe(std::uint8_t address, int timeoutMs) const noexcept(false)
    {
        const auto result = i2c_master_probe(handle_, address, timeoutMs);
        if (result == ESP_ERR_NOT_FOUND) {
            return false;
        }
        throwIfError(result, "Probe I2C address");
        return true;
    }

    // The bus must outlive the returned device.
    [[nodiscard]] I2cDevice addDevice(std::uint8_t address, std::uint32_t clockHz) const noexcept(false)
    {
        const i2c_device_config_t config{
            .dev_addr_length = I2C_ADDR_BIT_LEN_7,
            .device_address = address,
            .scl_speed_hz = clockHz,
            .scl_wait_us = 0,
            .flags = {},
        };
        i2c_master_dev_handle_t handle = nullptr;
        throwIfError(i2c_master_bus_add_device(handle_, &config, &handle), "Add I2C device");
        return I2cDevice{handle};
    }

private:
    i2c_master_bus_handle_t handle_ = nullptr;
};
