#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>

#include "diagnostics/FirmwareErrors.h"
#include <driver/i2c_master.h>
#include <esp_err.h>

class I2cDevice {
public:
    I2cDevice(const I2cDevice&) = delete;
    I2cDevice& operator=(const I2cDevice&) = delete;
    I2cDevice(I2cDevice&&) noexcept = default;

    void transmit(std::span<const std::uint8_t> bytes, int timeoutMs,
                  const char* operation = "I2C transmit") const noexcept(false)
    {
        const auto status = i2c_master_transmit(handle_.get(), bytes.data(), bytes.size(), timeoutMs);
        throwIfError(status, operation);
    }

    template <std::size_t N>
    [[nodiscard]] std::array<std::uint8_t, N> transmitReceive(
        std::span<const std::uint8_t> request, int timeoutMs,
        const char* operation = "I2C transmit-receive") const noexcept(false)
    {
        std::array<std::uint8_t, N> response{};
        const auto status = i2c_master_transmit_receive(handle_.get(), request.data(), request.size(),
                                                       response.data(), response.size(), timeoutMs);
        throwIfError(status, operation);
        return response;
    }
    template <std::size_t N>
    [[nodiscard]] std::array<std::uint8_t, N> transmitReceive(
        std::uint8_t request, int timeoutMs,
        const char* operation = "I2C transmit-receive") const noexcept(false)
    {
        return transmitReceive<N>({&request,1}, timeoutMs, operation);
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
