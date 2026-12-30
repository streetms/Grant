#pragma once

#include "GrantBleAuth.h"
#include "GrantSample.h"
#include "NimbleEventQueue.h"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <optional>

#include <host/ble_gatt.h>
#include <host/ble_hs.h>

struct ble_gap_event;
struct ble_hs_adv_fields;

class GrantBleService {
public:
    static void start() noexcept(false);
    static void notifySample(const GrantSample& sample) noexcept;

private:
    GrantBleService() = delete;

    enum class State { NotStarted, Starting, Initialized, Running, Failed };

    // NimBLE can reuse a connection handle while a sample is waiting in the queue.
    struct Subscription {
        std::uint16_t connection;
        std::uint16_t revision;
        bool operator==(const Subscription&) const = default;
    };

    static void initializeNimble() noexcept(false);
    static constexpr ble_gatt_chr_def characteristic(const ble_uuid128_t& uuid, ble_gatt_access_fn* accessCallback,
                                                     ble_gatt_chr_flags flags, std::uint16_t* valueHandle = nullptr) noexcept;
    static void registerServices() noexcept(false);

    template <std::size_t NameSize>
    static ble_hs_adv_fields makeAdvertisingFields(const char (&name)[NameSize], const ble_uuid128_t& uuid) noexcept;

    static void advertise() noexcept;
    static void updateSubscriber() noexcept;
    static int handleGapEvent(ble_gap_event* event, void*) noexcept;
    static void handleSync() noexcept;
    static void handleReset(int reason) noexcept;
    static void runHost(void*) noexcept;
    static int readProtocolVersion(std::uint16_t, std::uint16_t, ble_gatt_access_ctxt* context, void*) noexcept;
    static int onReadAuthentication(std::uint16_t connection, std::uint16_t, ble_gatt_access_ctxt* context, void*) noexcept;
    static int onWriteAuthentication(std::uint16_t connection, std::uint16_t, ble_gatt_access_ctxt* context, void*) noexcept;

    inline static constinit GrantBleAuth auth_{};
    inline static constinit std::uint8_t ownAddressType_{};
    inline static constinit std::atomic<State> state_{State::NotStarted};
    inline static constinit std::uint16_t sampleHandle_{};
    // Only the NimBLE host accesses the CCCD state. The producer sees the verified subscriber.
    inline static constinit std::uint16_t notifyConnection_{BLE_HS_CONN_HANDLE_NONE};
    inline static constinit std::atomic<Subscription> subscriber_{Subscription{BLE_HS_CONN_HANDLE_NONE, 0}};
    inline static constinit std::optional<NimbleEventQueue> eventQueue_{};
};
