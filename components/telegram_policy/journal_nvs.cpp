#include "journal_nvs.hpp"
#include "nvs.h"

namespace powerwatch {
namespace {
constexpr char space[] = "pw_journal";
constexpr char outages_key[] = "outages_v1";
constexpr char week_key[] = "voltage_v2";
constexpr char events_key[] = "events_v1";
constexpr char settings_key[] = "settings_v1";

constexpr const char* sent_key(OnceMessage kind) {
    return kind == OnceMessage::evening ? "report_day" : "outage_notice";
}

template <class Value>
bool load(const char* key, Value& out) {
    nvs_handle_t handle{};
    if (nvs_open(space, NVS_READONLY, &handle) != ESP_OK) return false;
    std::size_t size = sizeof(out);
    const auto rc = nvs_get_blob(handle, key, &out, &size);
    nvs_close(handle);
    return rc == ESP_OK && size == sizeof(out);
}

template <class Value>
bool save(const char* key, const Value& value) {
    nvs_handle_t handle{};
    if (nvs_open(space, NVS_READWRITE, &handle) != ESP_OK) return false;
    const bool ok = nvs_set_blob(handle, key, &value, sizeof(value)) == ESP_OK &&
                    nvs_commit(handle) == ESP_OK;
    nvs_close(handle);
    return ok;
}
}  // namespace

bool StoredJournal::load() {
    OutageJournal::Record record{};
    return powerwatch::load(outages_key, record) && journal_.restore(record);
}

bool StoredJournal::update(MainsState state, std::int64_t since, std::int64_t unix_now,
                           std::uint64_t now_ms) {
    if (journal_.update(state, since, unix_now)) {
        unsaved_ = true;  // a new change is saved at once, without a pause
        failures_ = 0;
        retry_ms_ = now_ms;
    }
    if (!unsaved_ || now_ms < retry_ms_) return true;
    unsaved_ = !save(outages_key, journal_.record());
    if (!unsaved_) return true;
    if (failures_ < 3) ++failures_;
    retry_ms_ = now_ms + std::uint64_t{failure_pause(failures_)} * 1000;
    return false;
}

std::int64_t load_sent(OnceMessage kind) {
    std::int64_t number = 0;
    return load(sent_key(kind), number) ? number : 0;
}

bool save_sent(OnceMessage kind, std::int64_t number) { return save(sent_key(kind), number); }

bool load_voltage_week(VoltageWeek& out) {
    VoltageWeek::Record record{};
    return load(week_key, record) && out.restore(record);
}

bool save_voltage_week(const VoltageWeek& week) { return save(week_key, week.record()); }

bool load_voltage_events(VoltageEvents& out) {
    VoltageEvents::Record record{};
    return load(events_key, record) && out.restore(record);
}

bool save_voltage_events(const VoltageEvents& events) { return save(events_key, events.record()); }

bool load_changes(SettingsChanges& out) {
    SettingsRecord record{};
    return load(settings_key, record) && restore_changes(record, out);
}

bool save_changes(const SettingsRecord& record) { return save(settings_key, record); }
}  // namespace powerwatch
