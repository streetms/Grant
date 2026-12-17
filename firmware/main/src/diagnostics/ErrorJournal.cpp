#include "diagnostics/ErrorJournal.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <type_traits>

#include "diagnostics/FirmwareErrors.h"
#include <esp_app_desc.h>
#include <esp_log.h>
#include "storage/NvsStorage.h"

struct ErrorJournal::Journal {
    static constexpr auto nvsKey = "errors";
    static constexpr std::uint8_t formatVersion = 1;
    static constexpr std::size_t capacity = 10;

    struct ErrorRecord {
        std::array<std::uint32_t, FirmwareError::maxBacktraceDepth> frames;
        std::array<std::uint8_t, 32> elfHash;
        std::int32_t code;
        std::uint8_t frameCount;
        std::array<char, 31> operation;
    };

    static_assert(sizeof(ErrorRecord) == 100);

    std::uint8_t version;
    std::uint8_t next;
    std::uint8_t count;
    std::uint8_t reserved;
    std::array<ErrorRecord, capacity> records;
};

constinit ErrorJournal::Journal ErrorJournal::journal_ = [] {
    static_assert(std::is_trivially_copyable_v<Journal> && sizeof(Journal) == 1004);
    return Journal{};
}();

void ErrorJournal::load(const NvsNamespace& nvs) noexcept(false)
{
    auto size = sizeof(journal_);
    const auto result = nvs.tryReadBlob(Journal::nvsKey, &journal_, size);
    if (result == NvsNamespace::BlobReadResult::NotFound) {
        journal_.records.fill({});
        journal_.version = Journal::formatVersion;
        journal_.next = 0;
        journal_.count = 0;
        journal_.reserved = 0;
        return;
    }
    if (size != sizeof(journal_) || journal_.version != Journal::formatVersion ||
        journal_.next >= Journal::capacity || journal_.count > Journal::capacity) {
        throw NvsError{ESP_ERR_INVALID_STATE, "Validate NVS journal"};
    }
}

void ErrorJournal::save(const FirmwareError& error) noexcept
{
    constexpr auto tag = "ErrorJournal";
    constexpr auto nvsNamespace = "diagnostic";
    try {
        const auto nvs = NvsStorage::open(nvsNamespace, NVS_READWRITE);
        load(nvs);

        auto& record = journal_.records[journal_.next];
        record = {};
        const auto frames = error.backtrace();
        std::ranges::copy(frames, record.frames.begin());
        std::ranges::copy(esp_app_get_description()->app_elf_sha256, record.elfHash.begin());
        record.code = error.code();
        record.frameCount = static_cast<std::uint8_t>(frames.size());
        std::snprintf(record.operation.data(), record.operation.size(), "%s", error.what());

        journal_.next = static_cast<std::uint8_t>((journal_.next + 1) % Journal::capacity);
        if (journal_.count < Journal::capacity) {
            ++journal_.count;
        }

        nvs.writeBlob(Journal::nvsKey, &journal_, sizeof(journal_));
    } catch (const NvsError& nvsError) {
        ESP_LOGW(tag, "%s: %s", nvsError.what(), esp_err_to_name(nvsError.code()));
    }
}
