#include "ble/GrantBleService.h"
#include "ble/GattAccessContext.h"
#include "diagnostics/FirmwareErrors.h"

#include <charconv>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <system_error>

#include <esp_err.h>
#include <esp_log.h>
#include <host/ble_hs.h>
#include <host/ble_hs_mbuf.h>
#include <host/util/util.h>
#include <nimble/nimble_port.h>
#include <nimble/nimble_port_freertos.h>
#include <services/gap/ble_svc_gap.h>
#include <services/gatt/ble_svc_gatt.h>

namespace {

constexpr auto tag = "GrantBLE";
constexpr char deviceName[] = "Grant";
constexpr std::uint8_t protocolVersion = 1;

constexpr ble_uuid128_t parseUuid128(const char (&text)[37]) noexcept(false)
{
    ble_uuid128_t uuid{.u = {.type = BLE_UUID_TYPE_128}, .value = {}};
    std::size_t offset = 0;

    // NimBLE stores the least significant byte first.
    for (std::size_t remaining = sizeof(uuid.value); remaining > 0; --remaining) {
        if (offset == 8 || offset == 13 || offset == 18 || offset == 23) {
            if (text[offset] != '-') {
                throw std::invalid_argument{"Expected a hyphen in UUID"};
            }
            ++offset;
        }

        const char* end = text + offset + 2;
        const auto [next, error] = std::from_chars(text + offset, end, uuid.value[remaining - 1], 16);
        if (error != std::errc{} || next != end) {
            throw std::invalid_argument{"Expected two hexadecimal digits in UUID"};
        }
        offset += 2;
    }
    return uuid;
}

constexpr auto serviceUuid = parseUuid128("9b653a6c-af19-491c-8412-430499345397");
constexpr auto versionUuid = parseUuid128("f7207da5-7838-453c-bb8b-30649cae434b");
constexpr auto authReadUuid = parseUuid128("9b653a6c-af19-491c-8412-430499345398");
constexpr auto authWriteUuid = parseUuid128("9b653a6c-af19-491c-8412-430499345399");
constexpr auto sampleUuid = parseUuid128(GrantSample::uuid);

} // namespace

void GrantBleService::updateSubscriber() noexcept
{
    const std::uint16_t connection = auth_.verified(notifyConnection_) ? notifyConnection_ : BLE_HS_CONN_HANDLE_NONE;
    auto subscription = subscriber_.load();
    if (subscription.connection != connection) {
        subscription.connection = connection;
        ++subscription.revision;
        subscriber_.store(subscription);
    }
}

void GrantBleService::notifySample(const GrantSample& sample) noexcept
{
    const auto subscription = subscriber_.load();
    if (subscription.connection == BLE_HS_CONN_HANDLE_NONE || !eventQueue_) {
        return;
    }

    // Drop the newest sample if the queue is full.
    (void)eventQueue_->post([subscription, sample]() noexcept {
        if (subscriber_.load() != subscription) {
            return;
        }
        if (auto* data = ble_hs_mbuf_from_flat(&sample, GrantSample::wireSize)) {
            ble_gatts_notify_custom(subscription.connection, sampleHandle_, data);
        }
    });
}

int GrantBleService::readProtocolVersion(std::uint16_t, std::uint16_t, ble_gatt_access_ctxt* context, void*) noexcept
{
    if (context->op != BLE_GATT_ACCESS_OP_READ_CHR) {
        return BLE_ATT_ERR_UNLIKELY;
    }

    return GattAccessContext{*context}.appendResponse({&protocolVersion, 1});
}

template <std::size_t NameSize>
ble_hs_adv_fields GrantBleService::makeAdvertisingFields(const char (&name)[NameSize], const ble_uuid128_t& uuid) noexcept
{
    constexpr std::uint8_t nameLength{NameSize - 1};
    ble_hs_adv_fields fields{};
    fields.flags = BLE_HS_ADV_F_BREDR_UNSUP;
    fields.uuids128 = &uuid;
    fields.num_uuids128 = 1;
    fields.uuids128_is_complete = 1;
    fields.name = reinterpret_cast<const std::uint8_t*>(name);
    fields.name_len = nameLength;
    fields.name_is_complete = 1;
    return fields;
}

void GrantBleService::advertise() noexcept
{
    const auto fields = makeAdvertisingFields(deviceName, serviceUuid);
    const int setFields = ble_gap_adv_set_fields(&fields);
    if (setFields != 0) {
        ESP_LOGE(tag, "Set advertising data failed: %d", setFields);
        return;
    }

    ble_gap_adv_params parameters{};
    parameters.conn_mode = BLE_GAP_CONN_MODE_UND;
    parameters.disc_mode = BLE_GAP_DISC_MODE_NON;
    const int result = ble_gap_adv_start(ownAddressType_, nullptr, BLE_HS_FOREVER, &parameters, handleGapEvent, nullptr);
    if (result != 0) {
        ESP_LOGE(tag, "Start advertising failed: %d", result);
        return;
    }
    ESP_LOGI(tag, "Advertising Grant service");
}

int GrantBleService::handleGapEvent(ble_gap_event* event, void*) noexcept
{
    switch (event->type) {
    case BLE_GAP_EVENT_CONNECT:
        if (event->connect.status == 0) {
            notifyConnection_ = BLE_HS_CONN_HANDLE_NONE;
            auth_.beginConnection(event->connect.conn_handle);
            updateSubscriber();
            ESP_LOGI(tag, "BLE client connected");
        } else {
            ESP_LOGW(tag, "Connection failed: %d", event->connect.status);
            advertise();
        }
        break;
    case BLE_GAP_EVENT_SUBSCRIBE:
        if (event->subscribe.attr_handle == sampleHandle_) {
            notifyConnection_ = event->subscribe.cur_notify ? event->subscribe.conn_handle : BLE_HS_CONN_HANDLE_NONE;
            updateSubscriber();
        }
        break;
    case BLE_GAP_EVENT_DISCONNECT:
        notifyConnection_ = BLE_HS_CONN_HANDLE_NONE;
        updateSubscriber();
        auth_.endConnection();
        ESP_LOGI(tag, "BLE client disconnected: %d", event->disconnect.reason);
        advertise();
        break;
    case BLE_GAP_EVENT_ADV_COMPLETE:
        ESP_LOGW(tag, "Advertising ended: %d", event->adv_complete.reason);
        advertise();
        break;
    default:
        break;
    }
    return 0;
}

void GrantBleService::handleSync() noexcept
{
    if (const int result = ble_hs_util_ensure_addr(0); result != 0) {
        ESP_LOGE(tag, "Prepare BLE address failed: %d", result);
        return;
    }
    if (const int result = ble_hs_id_infer_auto(0, &ownAddressType_); result != 0) {
        ESP_LOGE(tag, "Select BLE address failed: %d", result);
        return;
    }
    advertise();
}

void GrantBleService::handleReset(int reason) noexcept
{
    notifyConnection_ = BLE_HS_CONN_HANDLE_NONE;
    updateSubscriber();
    auth_.endConnection();
    ESP_LOGW(tag, "NimBLE host reset: %d", reason);
}

void GrantBleService::runHost(void*) noexcept
{
    nimble_port_run();
    nimble_port_freertos_deinit();
}

constexpr ble_gatt_chr_def GrantBleService::characteristic(const ble_uuid128_t& uuid, ble_gatt_access_fn* accessCallback,
                                                           ble_gatt_chr_flags flags, std::uint16_t* valueHandle) noexcept
{
    ble_gatt_chr_def definition{};
    definition.uuid = &uuid.u;
    definition.access_cb = accessCallback;
    definition.flags = flags;
    definition.val_handle = valueHandle;
    return definition;
}

void GrantBleService::registerServices() noexcept(false)
{
    static constexpr ble_gatt_chr_def characteristics[] = {
        characteristic(versionUuid, readProtocolVersion, BLE_GATT_CHR_F_READ),
        characteristic(authReadUuid, onReadAuthentication, BLE_GATT_CHR_F_READ),
        characteristic(authWriteUuid, onWriteAuthentication, BLE_GATT_CHR_F_WRITE),
        characteristic(
            sampleUuid,
            // NimBLE requires an access callback even for notify-only characteristics.
            [](std::uint16_t, std::uint16_t, ble_gatt_access_ctxt*, void*) noexcept -> int {
                return BLE_ATT_ERR_REQ_NOT_SUPPORTED;
            },
            BLE_GATT_CHR_F_NOTIFY,
            &sampleHandle_),
        {},
    };

    static constexpr ble_gatt_svc_def services[] = {
        {.type = BLE_GATT_SVC_TYPE_PRIMARY, .uuid = &serviceUuid.u, .includes = nullptr, .characteristics = characteristics},
        {},
    };

    ble_svc_gap_init();
    ble_svc_gatt_init();

    throwIfError<BleStartError>(ble_svc_gap_device_name_set(deviceName), "Set GAP device name");
    throwIfError<BleStartError>(ble_gatts_count_cfg(services), "Count Grant GATT resources");
    throwIfError<BleStartError>(ble_gatts_add_svcs(services), "Register Grant GATT service");
}

void GrantBleService::initializeNimble() noexcept(false)
{
    throwIfError<BleStartError>(nimble_port_init(), "Initialize NimBLE");
    state_ = State::Initialized;

    registerServices();
    ble_hs_cfg.sync_cb = handleSync;
    ble_hs_cfg.reset_cb = handleReset;
    eventQueue_.emplace();
    throwIfError<BleStartError>(nimble_port_freertos_init(runHost), "Start NimBLE host task");
}

void GrantBleService::start() noexcept(false)
{
    auto expected = State::NotStarted;
    if (!state_.compare_exchange_strong(expected, State::Starting)) {
        if (expected == State::Running) {
            return;
        }
        throw BleStartError{ESP_ERR_INVALID_STATE, "Start NimBLE"};
    }

    try {
        auth_.loadKey();
        initializeNimble();
    } catch (...) {
        eventQueue_.reset();
        if (state_ == State::Initialized && nimble_port_deinit() != ESP_OK) {
            state_ = State::Failed;
        } else {
            state_ = State::NotStarted;
        }
        throw;
    }
    state_ = State::Running;
}

int GrantBleService::onReadAuthentication(std::uint16_t connection, std::uint16_t, ble_gatt_access_ctxt* context, void*) noexcept
{
    const int result = auth_.read(connection, GattAccessContext{*context});
    updateSubscriber();
    return result;
}

int GrantBleService::onWriteAuthentication(std::uint16_t connection, std::uint16_t, ble_gatt_access_ctxt* context, void*) noexcept
{
    const int result = auth_.write(connection, GattAccessContext{*context});
    updateSubscriber();
    return result;
}
