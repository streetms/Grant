#pragma once

#include "diagnostics/EspError.h"

class NvsError final : public EspError {
public:
    using EspError::EspError;
};
