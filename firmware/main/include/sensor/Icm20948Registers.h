#pragma once

#include <bit>
#include <utility>

#include "Icm20948.h"

static_assert(sizeof(AccelerationRaw) == 6);
static_assert(std::endian::native == std::endian::little);

template <typename T>
    requires OneOf<T, std::uint8_t, AccelerationRaw>
T Icm20948::Registers::read(Register reg, const char* operation) const noexcept(false)
{
    selectBank(reg.bank);
    const auto bytes = device_.transmitReceive<sizeof(T)>(reg.address, timeoutMs, operation);
    auto value = std::bit_cast<T>(bytes);
    decodeRegisterByteOrder(value);
    return value;
}

inline void Icm20948::Registers::write(Register reg, std::uint8_t value, const char* operation) const noexcept(false)
{
    selectBank(reg.bank);
    const std::uint8_t request[]{reg.address, value};
    device_.transmit(request, timeoutMs, operation);
}

inline void Icm20948::Registers::selectBank(Bank bank) const noexcept(false)
{
    constexpr std::uint8_t REG_BANK_SEL = 0x7F;
    if (selectedBank_ == bank) {
        return;
    }
    invalidateBank();
    const auto bankBits = static_cast<std::uint8_t>(std::to_underlying(bank) << 4);
    const std::uint8_t request[]{REG_BANK_SEL, bankBits};
    device_.transmit(request, timeoutMs, "Select register bank");
    selectedBank_ = bank;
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
