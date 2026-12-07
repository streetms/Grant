#pragma once

class EspError;
class NvsNamespace;

class ErrorJournal {
public:
    ErrorJournal() = delete;

    static void save(const EspError& error) noexcept;

private:
    struct Journal;

    static void load(const NvsNamespace& nvs);
    static Journal journal_;
};
