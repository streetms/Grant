#pragma once

#include "diagnostics/EspError.h"

class SensorError final : public EspError {
public:
    explicit SensorError(const EspError& error) noexcept
        : EspError(error)
    {
    }
};
