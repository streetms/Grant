#pragma once

#include <concepts>
#include <cstdint>
#include <optional>

#include "i2c/I2cBus.h"

template <typename T, typename... Types>
concept OneOf = (std::same_as<T, Types> || ...);

struct AccelerationRaw {
    std::int16_t x;
    std::int16_t y;
    std::int16_t z;
};

class Icm20948 {
public:
    explicit Icm20948(const I2cBus& bus) noexcept(false);
    Icm20948(const Icm20948&) = delete;
    Icm20948& operator=(const Icm20948&) = delete;
    [[nodiscard]] AccelerationRaw readAcceleration() const noexcept(false);

private:
    enum class Bank : std::uint8_t { User0, User1, User2, User3 };

    struct Register {
        Bank bank;
        std::uint8_t address;
    };

    static constexpr Register whoAmIRegister{Bank::User0, 0x00};
    static constexpr Register powerManagement1{Bank::User0, 0x06};
    static constexpr Register powerManagement2{Bank::User0, 0x07};
    static constexpr Register accelXHigh{Bank::User0, 0x2D};

    class Registers {
    public:
        static constexpr int timeoutMs = 50;

        explicit Registers(const I2cDevice& device, std::optional<Bank> selectedBank = std::nullopt)
            : device_(device), selectedBank_(selectedBank) {}

        template <typename T>
            requires OneOf<T, std::uint8_t, AccelerationRaw>
        [[nodiscard]] T read(Register reg, const char* operation) const noexcept(false);

        void write(Register reg, std::uint8_t value, const char* operation) const noexcept(false);
        void invalidateBank() const noexcept { selectedBank_.reset(); }

    private:
        void selectBank(Bank bank) const noexcept(false);
        static void decodeRegisterByteOrder(std::uint8_t& value);
        static void decodeRegisterByteOrder(AccelerationRaw& sample);

        const I2cDevice& device_;
        mutable std::optional<Bank> selectedBank_;
    };

    [[nodiscard]] static I2cDevice findSensor(const I2cBus& bus) noexcept(false);
    void startAccelerometer() const noexcept(false);

    I2cDevice device_;
    Registers registers_;
};
