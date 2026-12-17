#pragma once

#include <cstdint>
#include <span>

struct os_mbuf;

class MbufView {
public:
    explicit MbufView(os_mbuf& buffer) noexcept
        : buffer_(buffer)
    {
    }

    [[nodiscard]] bool readExact(std::span<std::uint8_t> destination) const noexcept;
    [[nodiscard]] bool append(std::span<const std::uint8_t> data) noexcept;

private:
    os_mbuf& buffer_;
};
