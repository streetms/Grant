#include "storage/NvsStorage.h"
#include "diagnostics/FirmwareErrors.h"

#include <nvs_flash.h>

void NvsStorage::initialize() noexcept(false)
{
    if (const auto result = nvs_flash_init(); result != ESP_OK) {
        throw NvsError{result, "Initialize NVS"};
    }
}

NvsNamespace NvsStorage::open(const char* name, nvs_open_mode_t mode) noexcept(false)
{
    return NvsNamespace{name, mode};
}
