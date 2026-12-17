#pragma once

#include <cstdint>
#include <span>

class MbufView;
struct ble_gatt_access_ctxt;

class GattAccessContext {
public:
    explicit GattAccessContext(ble_gatt_access_ctxt& context) noexcept
        : context_(context)
    {
    }

    [[nodiscard]] bool readExact(std::span<std::uint8_t> destination) const noexcept;
    [[nodiscard]] int appendResponse(std::span<const std::uint8_t> response) const noexcept;

private:
    [[nodiscard]] MbufView buffer() const noexcept;

    ble_gatt_access_ctxt& context_;
};
