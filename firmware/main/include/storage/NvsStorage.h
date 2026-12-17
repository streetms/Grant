#pragma once

#include "NvsNamespace.h"

class NvsStorage {
public:
    NvsStorage() = delete;

    static void initialize() noexcept(false);
    [[nodiscard]] static NvsNamespace open(const char* name, nvs_open_mode_t mode) noexcept(false);
};
