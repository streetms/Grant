#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include <psa/crypto.h>

class HmacSha256Key {
public:
    static constexpr std::size_t tagSize = 16;

    explicit HmacSha256Key(std::span<const std::uint8_t> key) noexcept(false);
    ~HmacSha256Key() noexcept;

    HmacSha256Key(const HmacSha256Key&) = delete;
    HmacSha256Key& operator=(const HmacSha256Key&) = delete;

    [[nodiscard]] bool compute(std::span<const std::uint8_t> message,
                               std::span<std::uint8_t, tagSize> tag) const noexcept;
    [[nodiscard]] bool verify(std::span<const std::uint8_t> message,
                              std::span<const std::uint8_t, tagSize> tag) const noexcept;

private:
    mbedtls_svc_key_id_t keyId_{};
};
