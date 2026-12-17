#include "ble/GrantBleAuth.h"
#include "GrantAuthProtocol.h"
#include "ble/GattAccessContext.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstring>

#include <driver/uart.h>
#include <esp_log.h>
#include <esp_random.h>
#include <host/ble_hs.h>
#include <mbedtls/platform_util.h>
#include "diagnostics/FirmwareErrors.h"
#include "storage/NvsStorage.h"

namespace {

using grantAuthProtocol::Role;
using grantAuthProtocol::Value;

constexpr auto tag = "GrantAuth";
constexpr auto nvsNamespace = "ble";
constexpr auto nvsKey = "key";
constexpr int authenticationRejected = 0x80;
template <std::size_t Size>
struct KeyBuffer {
    std::array<std::uint8_t, Size> bytes{};

    ~KeyBuffer() noexcept
    {
        mbedtls_platform_zeroize(bytes.data(), bytes.size());
    }
};

} // namespace

void GrantBleAuth::readKeyFromUsb(Key& key) noexcept(false)
{
    constexpr char prefix[] = "GRANT-KEY1";
    constexpr auto prefixSize = sizeof(prefix) - 1;
    KeyBuffer<prefixSize + grantAuthProtocol::keySize> buffer;
    auto& frame = buffer.bytes;
    if (const auto result = uart_driver_install(UART_NUM_0, 256, 0, 0, nullptr, 0); result != ESP_OK) {
        throw BleStartError{result, "Install BLE key USB driver"};
    }

    ESP_LOGI(tag, "Waiting 15 seconds for first key over USB");
    const int size = uart_read_bytes(UART_NUM_0, frame.data(), frame.size(), pdMS_TO_TICKS(15000));
    uart_driver_delete(UART_NUM_0);

    if (size != static_cast<int>(frame.size()) ||
        std::memcmp(frame.data(), prefix, prefixSize) != 0) {
        throw BleStartError{ESP_FAIL, "Read BLE key over USB"};
    }
    std::copy_n(frame.begin() + prefixSize, key.size(), key.begin());
}

void GrantBleAuth::loadKey() noexcept(false)
{
    KeyBuffer<grantAuthProtocol::keySize> buffer;
    constexpr auto operation = "Load BLE authentication key";
    auto& key = buffer.bytes;
    auto size = key.size();
    {
        const auto nvs = NvsStorage::open(nvsNamespace, NVS_READWRITE);
        if (nvs.tryReadBlob(nvsKey, key.data(), size) == NvsNamespace::BlobReadResult::NotFound) {
            readKeyFromUsb(key);
            nvs.writeBlob(nvsKey, key.data(), key.size());
            ESP_LOGI(tag, "Authentication key saved");
        }
    }

    if (size != key.size()) {
        throw BleStartError{ESP_FAIL, operation};
    }
    key_.emplace(key);
}

void GrantBleAuth::beginConnection(std::uint16_t handle) noexcept
{
    session_ = {};
    if (key_) {
        session_.handle = handle;
        // The Bluetooth controller is running, so the hardware RNG has RF entropy.
        esp_fill_random(session_.instrumentNonce.data(), session_.instrumentNonce.size());
        session_.phase = Phase::AwaitingNonce;
    }
}

void GrantBleAuth::endConnection() noexcept
{
    session_ = {};
}

int GrantBleAuth::read(std::uint16_t connection, GattAccessContext context) noexcept
{
    if (connection != session_.handle || session_.phase == Phase::Inactive) {
        return authenticationRejected;
    }

    Value response = session_.instrumentNonce;
    if (session_.phase == Phase::Verified) {
        const auto message = grantAuthProtocol::message(Role::Instrument, session_.instrumentNonce, session_.applicationNonce);
        if (!key_->compute(message, response)) {
            endConnection();
            return BLE_ATT_ERR_UNLIKELY;
        }
    }

    return context.appendResponse(response);
}

int GrantBleAuth::write(std::uint16_t connection, GattAccessContext context) noexcept
{
    if (connection != session_.handle || (session_.phase != Phase::AwaitingNonce && session_.phase != Phase::AwaitingProof)) {
        return authenticationRejected;
    }

    Value response{};
    if (!context.readExact(response)) {
        endConnection();
        return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
    }

    if (session_.phase == Phase::AwaitingNonce) {
        session_.applicationNonce = response;
        session_.phase = Phase::AwaitingProof;
        return 0;
    }

    const auto message = grantAuthProtocol::message(Role::Application, session_.instrumentNonce, session_.applicationNonce);
    if (!key_->verify(message, response)) {
        endConnection();
        ESP_LOGW(tag, "Application proof rejected");
        return authenticationRejected;
    }

    session_.phase = Phase::Verified;
    ESP_LOGI(tag, "Application verified");
    return 0;
}
