#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <span>

#include <esp_err.h>

class FirmwareError : public std::exception {
public:
    static constexpr std::size_t maxBacktraceDepth = 8;

    FirmwareError(std::int32_t code, const char* operation) noexcept;

    [[nodiscard]] std::int32_t code() const noexcept
    {
        return code_;
    }

    [[nodiscard]] const char* what() const noexcept override
    {
        return operation_;
    }

    [[nodiscard]] std::span<const std::uint32_t> backtrace() const noexcept
    {
        return {backtrace_.data(), frameCount_};
    }

private:
    std::int32_t code_;
    const char* operation_;
    std::array<std::uint32_t, maxBacktraceDepth> backtrace_{};
    std::size_t frameCount_ = 0;
};

class EspError : public FirmwareError {
public:
    EspError(esp_err_t code, const char* operation) noexcept
        : FirmwareError(code, operation)
    {
    }
};

class NvsError final : public EspError {
public:
    using EspError::EspError;
};

class SensorError final : public FirmwareError {
public:
    explicit SensorError(const EspError& error) noexcept
        : FirmwareError(error)
    {
    }
};

class BleStartError final : public FirmwareError {
public:
    using FirmwareError::FirmwareError;
};

class PsaError final : public FirmwareError {
public:
    using FirmwareError::FirmwareError;
};

template <typename Error = EspError>
void throwIfError(esp_err_t code, const char* operation) noexcept(false)
{
    if (code != ESP_OK) {
        throw Error{code, operation};
    }
}
