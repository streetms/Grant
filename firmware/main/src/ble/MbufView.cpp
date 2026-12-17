#include "ble/MbufView.h"

#include <limits>

#include <host/ble_hs.h>

namespace {

constexpr auto maxMbufSize = std::numeric_limits<std::uint16_t>::max();

} // namespace

bool MbufView::readExact(std::span<std::uint8_t> destination) const noexcept
{
    if (destination.size() > maxMbufSize) {
        return false;
    }

    std::uint16_t copied{};
    return ble_hs_mbuf_to_flat(&buffer_, destination.data(), static_cast<std::uint16_t>(destination.size()), &copied) == 0
        && copied == destination.size();
}

bool MbufView::append(std::span<const std::uint8_t> data) noexcept
{
    if (data.size() > maxMbufSize) {
        return false;
    }

    return os_mbuf_append(&buffer_, data.data(), static_cast<std::uint16_t>(data.size())) == 0;
}
