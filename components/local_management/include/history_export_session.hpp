#pragma once
#include "history_export_snapshot.hpp"
#include "read_session.hpp"
#include <optional>

namespace powerwatch::management {

// One-shot offline page generator. The owner serializes every call,
// excludes source writes during begin, and supplies trusted peer/time
// evidence. A generated page is not proof of a successful network write.
template<std::size_t Capacity=120>
class HistoryExportSession {
public:
    HistoryExportSession()=default;
    HistoryExportSession(const HistoryExportSession&)=delete;
    HistoryExportSession& operator=(const HistoryExportSession&)=delete;

    bool begin(const VoltageHistory<Capacity>& history,const HistoryScope& scope,
               PeerEvidence peer,std::uint64_t now) {
        if (phase_!=Phase::fresh || !valid_history_scope(scope) ||
            !gate_.begin(peer,now) || !gate_.claim(peer,now).authenticated) {
            close();
            return false;
        }
        snapshot_.emplace(history,scope);
        phase_=Phase::reading;
        return true;
    }

    HistoryCsvPage next(PeerEvidence peer,std::uint64_t now,
                        char* output,std::size_t capacity) {
        if (output && capacity) output[0]=0;
        if (phase_!=Phase::reading || !gate_.send_allowed(peer,now)) {
            close();
            return {};
        }
        const auto page=snapshot_->page(offset_,output,capacity);
        if (!page.bytes) {
            close();
            return {};
        }
        offset_=page.next;
        produced_=true;
        if (page.complete) {
            snapshot_.reset();
            phase_=Phase::drained;
        }
        return page;
    }

    // Recheck admission before the caller uses a generated page.
    // The caller owns buffer lifetime, transport, and final closure.
    bool send_allowed(PeerEvidence peer,std::uint64_t now) {
        if (!produced_ || (phase_!=Phase::reading && phase_!=Phase::drained) ||
            !gate_.send_allowed(peer,now)) {
            close();
            return false;
        }
        return true;
    }

    void close() {
        snapshot_.reset();
        gate_.close();
        phase_=Phase::closed;
        produced_=false;
    }

private:
    enum class Phase { fresh, reading, drained, closed };
    std::optional<HistoryExportSnapshot<Capacity>> snapshot_;
    ReadSession gate_;
    std::size_t offset_=0;
    Phase phase_=Phase::fresh;
    bool produced_=false;
};

}
