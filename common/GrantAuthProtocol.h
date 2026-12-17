#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>

namespace grantAuthProtocol {

inline constexpr std::size_t keySize = 32;
inline constexpr std::size_t valueSize = 16;
using Value = std::array<std::uint8_t, valueSize>;

enum class Role : std::uint8_t { Application = 1, Instrument = 2 };

// HMAC-SHA-256-128 over a fixed domain, role, instrument nonce and application nonce.
inline auto message(Role role, const Value& instrumentNonce, const Value& applicationNonce)
{
    constexpr char domain[] = "GrantAuth1";
    constexpr auto domainLength = sizeof(domain) - 1;
    std::array<std::uint8_t, domainLength + 1 + 2 * valueSize> bytes{};
    auto next = std::copy_n(domain, domainLength, bytes.begin());
    *next++ = static_cast<std::uint8_t>(role);
    next = std::copy(instrumentNonce.begin(), instrumentNonce.end(), next);
    std::copy(applicationNonce.begin(), applicationNonce.end(), next);
    return bytes;
}

} // namespace grantAuthProtocol
