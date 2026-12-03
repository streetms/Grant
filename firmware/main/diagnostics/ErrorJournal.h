#pragma once

class EspError;

namespace errorJournal {

void initializeAndPrint() noexcept;
void save(const EspError& error) noexcept;

} // namespace errorJournal
