#pragma once

#include <cstddef>

#include <nvs.h>

class NvsNamespace {
public:
    enum class BlobReadResult { Found, NotFound };

    ~NvsNamespace() noexcept;

    NvsNamespace(const NvsNamespace&) = delete;
    NvsNamespace& operator=(const NvsNamespace&) = delete;

    [[nodiscard]] BlobReadResult tryReadBlob(const char* key, void* data, std::size_t& size) const noexcept(false);
    void writeBlob(const char* key, const void* data, std::size_t size) const noexcept(false);

private:
    friend class NvsStorage;

    NvsNamespace(const char* name, nvs_open_mode_t mode) noexcept(false);

    nvs_handle_t handle_{};
};
