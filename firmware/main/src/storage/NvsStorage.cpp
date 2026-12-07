#include "storage/NvsStorage.h"
#include "storage/NvsError.h"

#include <nvs_flash.h>

void NvsStorage::initialize()
{
    if (const auto result = nvs_flash_init(); result != ESP_OK) {
        throw NvsError{result, "Initialize NVS"};
    }
}

NvsNamespace NvsStorage::open(const char* name, nvs_open_mode_t mode)
{
    return NvsNamespace{name, mode};
}
