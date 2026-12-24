#pragma once
#include "outage_journal.hpp"

namespace powerwatch {
// Keeps the outage journal in the settings memory, so it survives a restart.
// It is written only when the power goes off or comes back.
// load: false when there is no journal yet or it is damaged.
bool load_outage_journal(OutageJournal& out);
bool save_outage_journal(const OutageJournal& journal);
}  // namespace powerwatch
