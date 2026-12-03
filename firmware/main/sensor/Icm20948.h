#pragma once

#include <concepts>
#include <cstdint>
#include <optional>

#include "esp_err.h"
#include "i2c/I2cBus.h"
#include "i2c/I2cDevice.h"

struct AccelerationRaw {
    std::int16_t x;
    std::int16_t y;
    std::int16_t z;
};

class Icm20948 {
public:
    explicit Icm20948(const I2cBus& bus);
    Icm20948(const Icm20948&) = delete;
    Icm20948& operator=(const Icm20948&) = delete;
    [[nodiscard]] std::optional<AccelerationRaw> readAcceleration() const;

private:
    class Registers {
    public:
        static constexpr int timeoutMs = 50;

        explicit Registers(const I2cDevice& device) : device_(device) {}

        template <typename T>
            requires (std::same_as<T, std::uint8_t> || std::same_as<T, AccelerationRaw>)
        [[nodiscard]] std::optional<T> read(std::uint8_t reg) const;

        [[nodiscard]] esp_err_t write(std::uint8_t reg, std::uint8_t value) const;

    private:
        static void decodeRegisterByteOrder(std::uint8_t& value);
        static void decodeRegisterByteOrder(AccelerationRaw& sample);

        const I2cDevice& device_;
    };

    [[nodiscard]] static I2cDevice findSensor(const I2cBus& bus);
    void startAccelerometer();

    I2cDevice device_;
    Registers registers_;
};
