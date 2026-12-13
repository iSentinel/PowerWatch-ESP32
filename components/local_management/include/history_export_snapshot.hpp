#pragma once
#include "history_csv.hpp"

namespace powerwatch::management {

// Capture by the history owner, with exclusive access during construction.
// No retained source reference; later appends cannot change this export.
// Scope is caller-qualified; this is not authentication or a thread lease.
template<std::size_t Capacity=120>
class HistoryExportSnapshot {
public:
    HistoryExportSnapshot(const VoltageHistory<Capacity>& history,
                          const HistoryScope& scope):
        history_(history),scope_(scope) {}

    HistoryExportSnapshot(const HistoryExportSnapshot&)=delete;
    HistoryExportSnapshot& operator=(const HistoryExportSnapshot&)=delete;

    bool valid() const { return valid_history_scope(scope_); }
    std::size_t size() const { return valid()?history_.size():0; }

    HistoryCsvPage page(std::size_t offset,char* output,
                        std::size_t capacity) const {
        return history_csv_page(history_,scope_,offset,output,capacity);
    }

private:
    const VoltageHistory<Capacity> history_;
    const HistoryScope scope_;
};

}
