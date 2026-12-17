#pragma once

class FirmwareError;
class NvsNamespace;

class ErrorJournal {
public:
    ErrorJournal() = delete;

    static void save(const FirmwareError& error) noexcept;

private:
    struct Journal;

    static void load(const NvsNamespace& nvs) noexcept(false);
    static Journal journal_;
};
