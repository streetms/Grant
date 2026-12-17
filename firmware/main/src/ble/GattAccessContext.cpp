#include "ble/GattAccessContext.h"
#include "ble/MbufView.h"

#include <host/ble_hs.h>

MbufView GattAccessContext::buffer() const noexcept
{
    return MbufView{*context_.om};
}

bool GattAccessContext::readExact(std::span<std::uint8_t> destination) const noexcept
{
    return buffer().readExact(destination);
}

int GattAccessContext::appendResponse(std::span<const std::uint8_t> response) const noexcept
{
    if (!buffer().append(response)) {
        return BLE_ATT_ERR_INSUFFICIENT_RES;
    }
    return 0;
}
