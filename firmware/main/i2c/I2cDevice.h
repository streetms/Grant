#pragma once

#include <cstdint>
#include <memory>
#include <span>

#include "driver/i2c_master.h"
#include "esp_err.h"

class I2cDevice {
public:
    I2cDevice(const I2cDevice&) = delete;
    I2cDevice& operator=(const I2cDevice&) = delete;
    I2cDevice(I2cDevice&&) noexcept = default;

    [[nodiscard]] esp_err_t transmit(std::span<const std::uint8_t> bytes, int timeoutMs) const
    {
        return i2c_master_transmit(handle_.get(), bytes.data(), bytes.size(), timeoutMs);
    }

    [[nodiscard]] esp_err_t transmitReceive(std::span<const std::uint8_t> request,
                                         std::span<std::uint8_t> response, int timeoutMs) const
    {
        return i2c_master_transmit_receive(handle_.get(), request.data(), request.size(),
                                           response.data(), response.size(), timeoutMs);
    }

private:
    friend class I2cBus;

    struct Deleter {
        void operator()(i2c_master_dev_handle_t device) const noexcept
        {
            ESP_ERROR_CHECK_WITHOUT_ABORT(i2c_master_bus_rm_device(device));
        }
    };

    explicit I2cDevice(i2c_master_dev_handle_t handle) noexcept : handle_(handle) {}

    std::unique_ptr<i2c_master_dev_t, Deleter> handle_;
};
