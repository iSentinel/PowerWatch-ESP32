#include "journal_nvs.hpp"
#include "nvs.h"

namespace powerwatch {
namespace {
constexpr char space[] = "pw_journal";
constexpr char key[] = "outages_v1";

bool save(const OutageJournal& journal) {
    nvs_handle_t handle{};
    if (nvs_open(space, NVS_READWRITE, &handle) != ESP_OK) return false;
    const auto record = journal.record();
    const bool ok = nvs_set_blob(handle, key, record.data(), sizeof(record)) == ESP_OK &&
                    nvs_commit(handle) == ESP_OK;
    nvs_close(handle);
    return ok;
}
}  // namespace

bool StoredJournal::load() {
    nvs_handle_t handle{};
    if (nvs_open(space, NVS_READONLY, &handle) != ESP_OK) return false;
    OutageJournal::Record record{};
    std::size_t size = sizeof(record);
    const auto rc = nvs_get_blob(handle, key, record.data(), &size);
    nvs_close(handle);
    return rc == ESP_OK && size == sizeof(record) && journal_.restore(record);
}

bool StoredJournal::update(MainsState state, std::int64_t since, std::int64_t unix_now,
                           std::uint64_t now_ms) {
    if (journal_.update(state, since, unix_now)) {
        unsaved_ = true;  // a new change is saved at once, without a pause
        failures_ = 0;
        retry_ms_ = now_ms;
    }
    if (!unsaved_ || now_ms < retry_ms_) return true;
    unsaved_ = !save(journal_);
    if (!unsaved_) return true;
    if (failures_ < 3) ++failures_;
    retry_ms_ = now_ms + std::uint64_t{failure_pause(failures_)} * 1000;
    return false;
}
}  // namespace powerwatch
