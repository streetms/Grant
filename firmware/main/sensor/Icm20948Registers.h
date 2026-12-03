#pragma once

#include <array>
#include <bit>
#include <cstring>

#include "Icm20948.h"
#include "esp_log.h"

static_assert(sizeof(AccelerationRaw) == 6);
static_assert(std::endian::native == std::endian::little);

template <typename T>
    requires (std::same_as<T, std::uint8_t> || std::same_as<T, AccelerationRaw>)
std::optional<T> Icm20948::Registers::read(std::uint8_t reg) const
{
    std::array<std::uint8_t, sizeof(T)> bytes{};
    const auto result = device_.transmitReceive({&reg, 1}, bytes, timeoutMs);
    if (result != ESP_OK) {
        ESP_LOGW("ICM20948", "I2C register 0x%02X read failed: %s",
                 static_cast<unsigned>(reg), esp_err_to_name(result));
        return std::nullopt;
    }

    T value{};
    std::memcpy(&value, bytes.data(), bytes.size());
    decodeRegisterByteOrder(value);
    return value;
}

inline esp_err_t Icm20948::Registers::write(std::uint8_t reg, std::uint8_t value) const
{
    const std::uint8_t request[]{reg, value};
    return device_.transmit(request, timeoutMs);
}

inline void Icm20948::Registers::decodeRegisterByteOrder(std::uint8_t&)
{
    // A single-byte register already has the correct representation.
}

inline void Icm20948::Registers::decodeRegisterByteOrder(AccelerationRaw& sample)
{
    sample.x = std::byteswap(sample.x);
    sample.y = std::byteswap(sample.y);
    sample.z = std::byteswap(sample.z);
}
