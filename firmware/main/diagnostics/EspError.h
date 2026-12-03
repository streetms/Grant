#pragma once

#include <exception>

#include "esp_err.h"

class EspError final : public std::exception {
public:
    EspError(esp_err_t code, const char* operation) noexcept
        : code_(code), operation_(operation) {}

    [[nodiscard]] esp_err_t code() const noexcept
    {
        return code_;
    }

    [[nodiscard]] const char* what() const noexcept override
    {
        return operation_;
    }

private:
    esp_err_t code_;
    const char* operation_;
};

inline void throwIfError(esp_err_t code, const char* operation)
{
    if (code != ESP_OK) {
        throw EspError{code, operation};
    }
}
