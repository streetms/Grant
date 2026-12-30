#pragma once

#include "GrantAuthProtocol.h"
#include "crypto/HmacSha256Key.h"

#include <array>
#include <cstdint>
#include <optional>

class GattAccessContext;

class GrantBleAuth {
public:
    void loadKey() noexcept(false);
    void beginConnection(std::uint16_t handle) noexcept;
    void endConnection() noexcept;
    [[nodiscard]] bool verified(std::uint16_t connection) const noexcept
    {
        return session_.handle == connection && session_.phase == Phase::Verified;
    }

    int read(std::uint16_t connection, GattAccessContext context) noexcept;
    int write(std::uint16_t connection, GattAccessContext context) noexcept;

private:
    using Key = std::array<std::uint8_t, grantAuthProtocol::keySize>;
    enum class Phase { Inactive, AwaitingNonce, AwaitingProof, Verified };

    struct Connection {
        std::uint16_t handle{};
        grantAuthProtocol::Value instrumentNonce{};
        grantAuthProtocol::Value applicationNonce{};
        Phase phase = Phase::Inactive;
    };

    static void readKeyFromUsb(Key& key) noexcept(false);

    std::optional<HmacSha256Key> key_;
    // The NimBLE host task owns the live connection state.
    Connection session_{};
};
