#include "journal_nvs.hpp"
#include "nvs.h"

namespace powerwatch {
namespace {
constexpr char space[] = "pw_journal";
constexpr char key[] = "outages_v1";
}  // namespace

bool load_outage_journal(OutageJournal& out) {
    nvs_handle_t handle{};
    if (nvs_open(space, NVS_READONLY, &handle) != ESP_OK) return false;
    OutageJournal::Record record{};
    std::size_t size = sizeof(record);
    const auto rc = nvs_get_blob(handle, key, record.data(), &size);
    nvs_close(handle);
    return rc == ESP_OK && size == sizeof(record) && out.restore(record);
}

bool save_outage_journal(const OutageJournal& journal) {
    nvs_handle_t handle{};
    if (nvs_open(space, NVS_READWRITE, &handle) != ESP_OK) return false;
    const auto record = journal.record();
    const bool ok = nvs_set_blob(handle, key, record.data(), sizeof(record)) == ESP_OK &&
                    nvs_commit(handle) == ESP_OK;
    nvs_close(handle);
    return ok;
}
}  // namespace powerwatch
