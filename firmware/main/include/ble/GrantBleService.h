#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>

#include <host/ble_gatt.h>

class GrantBleAuth;
struct ble_gap_event;
struct ble_hs_adv_fields;

class GrantBleService {
public:
    static void start() noexcept(false);

private:
    GrantBleService() = delete;

    enum class State { NotStarted, Starting, Initialized, Running, Failed };

    static void initializeNimble() noexcept(false);
    static constexpr ble_gatt_chr_def characteristic(const ble_uuid128_t& uuid, ble_gatt_access_fn* accessCallback,
                                                     ble_gatt_chr_flags flags) noexcept;
    static void registerServices() noexcept(false);

    template <std::size_t NameSize>
    static ble_hs_adv_fields makeAdvertisingFields(const char (&name)[NameSize], const ble_uuid128_t& uuid) noexcept;

    static void advertise() noexcept;
    static int handleGapEvent(ble_gap_event* event, void*) noexcept;
    static void handleSync() noexcept;
    static void handleReset(int reason) noexcept;
    static void runHost(void*) noexcept;
    static int readProtocolVersion(std::uint16_t, std::uint16_t, ble_gatt_access_ctxt* context, void*) noexcept;
    static int onReadAuthentication(std::uint16_t connection, std::uint16_t, ble_gatt_access_ctxt* context, void*) noexcept;
    static int onWriteAuthentication(std::uint16_t connection, std::uint16_t, ble_gatt_access_ctxt* context, void*) noexcept;

    static GrantBleAuth auth_;
    static std::uint8_t ownAddressType_;
    static std::atomic<State> state_;
};
