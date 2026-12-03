#include "ErrorJournal.h"

#include <algorithm>
#include <array>
#include <cinttypes>
#include <cstdio>
#include <type_traits>

#include "EspError.h"
#include "esp_app_desc.h"
#include "esp_log.h"
#include "nvs.h"
#include "nvs_flash.h"

namespace {

constexpr auto tag = "ErrorJournal";
constexpr auto nvsNamespace = "grant_diag";
constexpr auto nvsKey = "errors";
constexpr std::uint8_t formatVersion = 1;
constexpr std::size_t capacity = 10;

struct ErrorRecord {
    std::array<std::uint32_t, EspError::maxBacktraceDepth> frames;
    std::array<std::uint8_t, 32> elfHash;
    std::int32_t code;
    std::uint8_t frameCount;
    std::array<char, 31> operation;
};

struct Journal {
    std::uint8_t version;
    std::uint8_t next;
    std::uint8_t count;
    std::uint8_t reserved;
    std::array<ErrorRecord, capacity> records;
};

static_assert(sizeof(ErrorRecord) == 100);
static_assert(std::is_trivially_copyable_v<Journal> && sizeof(Journal) <= 1024);

// Used only by app_main. Keep the NVS buffer off the task stack.
Journal journal{};

esp_err_t load(nvs_handle_t handle) noexcept
{
    auto size = sizeof(journal);
    const auto result = nvs_get_blob(handle, nvsKey, &journal, &size);
    if (result == ESP_ERR_NVS_NOT_FOUND) {
        journal.records.fill({});
        journal.version = formatVersion;
        journal.next = 0;
        journal.count = 0;
        journal.reserved = 0;
        return ESP_OK;
    }
    if (result != ESP_OK) {
        return result;
    }
    if (size != sizeof(journal) || journal.version != formatVersion ||
        journal.next >= capacity || journal.count > capacity) {
        return ESP_ERR_INVALID_STATE;
    }
    return ESP_OK;
}

void printRecord(const ErrorRecord& record, std::size_t index) noexcept
{
    std::printf("error_journal %zu: %s (%" PRId32 "), operation=%.*s\n",
                index + 1, esp_err_to_name(record.code), record.code,
                static_cast<int>(record.operation.size()), record.operation.data());
    std::printf("  elf_sha256=");
    for (const auto byte : record.elfHash) {
        std::printf("%02x", static_cast<unsigned>(byte));
    }
    std::printf("\n  pc_hex=");
    const auto count = std::min<std::size_t>(record.frameCount, record.frames.size());
    for (std::size_t i = 0; i < count; ++i) {
        // Bare hex keeps the monitor from decoding old addresses with the current ELF.
        std::printf(" %08" PRIx32, record.frames[i]);
    }
    std::putchar('\n');
}

} // namespace

void errorJournal::initializeAndPrint() noexcept
{
    const auto init = nvs_flash_init();
    if (init != ESP_OK) {
        ESP_LOGW(tag, "NVS init failed: %s", esp_err_to_name(init));
        return;
    }

    nvs_handle_t handle{};
    const auto opened = nvs_open(nvsNamespace, NVS_READONLY, &handle);
    if (opened == ESP_ERR_NVS_NOT_FOUND) {
        return;
    }
    if (opened != ESP_OK) {
        ESP_LOGW(tag, "Open journal for reading failed: %s", esp_err_to_name(opened));
        return;
    }
    const auto loaded = load(handle);
    nvs_close(handle);
    if (loaded != ESP_OK) {
        ESP_LOGW(tag, "Read journal failed: %s", esp_err_to_name(loaded));
        return;
    }

    const auto oldest = (journal.next + capacity - journal.count) % capacity;
    for (std::size_t i = 0; i < journal.count; ++i) {
        printRecord(journal.records[(oldest + i) % capacity], i);
    }
}

void errorJournal::save(const EspError& error) noexcept
{
    nvs_handle_t handle{};
    const auto opened = nvs_open(nvsNamespace, NVS_READWRITE, &handle);
    if (opened != ESP_OK) {
        ESP_LOGW(tag, "Open journal for writing failed: %s", esp_err_to_name(opened));
        return;
    }
    const auto loaded = load(handle);
    if (loaded != ESP_OK) {
        nvs_close(handle);
        ESP_LOGW(tag, "Read journal before writing failed: %s", esp_err_to_name(loaded));
        return;
    }

    auto& record = journal.records[journal.next];
    record = {};
    const auto frames = error.backtrace();
    std::ranges::copy(frames, record.frames.begin());
    std::ranges::copy(esp_app_get_description()->app_elf_sha256, record.elfHash.begin());
    record.code = error.code();
    record.frameCount = static_cast<std::uint8_t>(frames.size());
    std::snprintf(record.operation.data(), record.operation.size(), "%s", error.what());

    journal.next = static_cast<std::uint8_t>((journal.next + 1) % capacity);
    if (journal.count < capacity) {
        ++journal.count;
    }

    const auto written = nvs_set_blob(handle, nvsKey, &journal, sizeof(journal));
    const auto result = written == ESP_OK ? nvs_commit(handle) : written;
    nvs_close(handle);
    if (result != ESP_OK) {
        ESP_LOGW(tag, "Save journal failed: %s", esp_err_to_name(result));
    }
}
