#include "storage/NvsNamespace.h"
#include "diagnostics/FirmwareErrors.h"

NvsNamespace::NvsNamespace(const char* name, nvs_open_mode_t mode) noexcept(false)
{
    if (const auto result = nvs_open(name, mode, &handle_); result != ESP_OK) {
        throw NvsError{result, "Open NVS namespace"};
    }
}

NvsNamespace::~NvsNamespace() noexcept
{
    nvs_close(handle_);
}

NvsNamespace::BlobReadResult NvsNamespace::tryReadBlob(const char* key, void* data, std::size_t& size) const noexcept(false)
{
    const auto result = nvs_get_blob(handle_, key, data, &size);
    if (result == ESP_ERR_NVS_NOT_FOUND) {
        return BlobReadResult::NotFound;
    }
    if (result != ESP_OK) {
        throw NvsError{result, "Read NVS blob"};
    }
    return BlobReadResult::Found;
}

void NvsNamespace::writeBlob(const char* key, const void* data, std::size_t size) const noexcept(false)
{
    if (const auto result = nvs_set_blob(handle_, key, data, size); result != ESP_OK) {
        throw NvsError{result, "Write NVS blob"};
    }
    if (const auto result = nvs_commit(handle_); result != ESP_OK) {
        throw NvsError{result, "Commit NVS changes"};
    }
}
