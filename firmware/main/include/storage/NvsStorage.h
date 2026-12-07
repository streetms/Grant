#pragma once

#include "NvsNamespace.h"

class NvsStorage {
public:
    NvsStorage() = delete;

    static void initialize();
    [[nodiscard]] static NvsNamespace open(const char* name, nvs_open_mode_t mode);
};
