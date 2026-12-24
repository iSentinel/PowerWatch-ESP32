#pragma once
#include "board_settings.hpp"
#include "delivery_recovery.hpp"
#include "outage_journal.hpp"
#include "voltage_events.hpp"
#include "voltage_week.hpp"

namespace powerwatch {
// The outage journal together with its copy in the settings memory, so it
// survives a restart. It is saved when the power goes off or comes back. A
// failed save is repeated after 1, 5 and then every 30 minutes, also when
// nothing changes: otherwise a restart could bring back an outage that has
// already ended.
class StoredJournal {
public:
    // False when there is no saved journal yet or it is damaged.
    bool load();

    // state, since, unix_now: see OutageJournal::update.
    // now_ms: time since the start of the board, for the pauses.
    // Returns false when a save has failed just now.
    bool update(MainsState state, std::int64_t since, std::int64_t unix_now, std::uint64_t now_ms);

    const OutageJournal& journal() const { return journal_; }

private:
    OutageJournal journal_{};
    bool unsaved_ = false;
    std::uint8_t failures_ = 0;  // failed saves in a row, up to 3
    std::uint64_t retry_ms_ = 0;
};

// Messages that are sent once. The number of the last one is saved, so a
// restart does not repeat it: the day of the evening message and the start of
// the announced outage. 0 when there was none yet.
enum class OnceMessage { evening, outage };
std::int64_t load_sent(OnceMessage kind);
bool save_sent(OnceMessage kind, std::int64_t number);

// The voltage of the last 7 days. load: false when nothing is saved yet or it
// is damaged.
bool load_voltage_week(VoltageWeek& out);
bool save_voltage_week(const VoltageWeek& week);

// The latest voltage events, with the same rules.
bool load_voltage_events(VoltageEvents& out);
bool save_voltage_events(const VoltageEvents& events);

// Settings that were changed in Telegram. load: false when nothing is saved
// yet or it is damaged; out then stays as it was.
bool load_changes(SettingsChanges& out);
bool save_changes(const SettingsRecord& record);
}  // namespace powerwatch
