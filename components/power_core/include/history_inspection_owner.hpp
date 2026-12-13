#pragma once
#include "history_retention.hpp"
#include <limits>

namespace powerwatch {

// Offline single-task model. No mutex, storage handle, mount or write authority.
enum class InspectionOwnerState { disabled, idle, inspecting, faulted };

class HistoryInspectionOwner {
public:
    struct Claim {
        const HistoryInspectionOwner* owner=nullptr;
        std::uint64_t sequence=0;
        HistoryScope scope{};
    };

    HistoryInspectionOwner()=default;
    HistoryInspectionOwner(const HistoryInspectionOwner&)=delete;
    HistoryInspectionOwner& operator=(const HistoryInspectionOwner&)=delete;

    bool enable(const HistoryScope& scope) {
        if (state_!=InspectionOwnerState::disabled || !valid_history_scope(scope))
            return false;
        scope_=scope;
        state_=InspectionOwnerState::idle;
        return true;
    }

    bool disable() {
        if (state_!=InspectionOwnerState::idle) return false;
        scope_={};
        state_=InspectionOwnerState::disabled;
        return true;
    }

    bool begin(Claim& out) {
        out={};
        if (state_!=InspectionOwnerState::idle ||
            sequence_==std::numeric_limits<std::uint64_t>::max()) return false;
        out={this,++sequence_,scope_};
        state_=InspectionOwnerState::inspecting;
        return true;
    }

    // The owner performs the inspection itself, using its active scope.
    // Caller supplies an already-open stable read-only stream and excludes
    // other users of that stream. No open, close, mount or mutation here.
    bool inspect(const Claim& claim,std::FILE* file,SizedHistoryInspection& out) {
        out={};
        if (state_!=InspectionOwnerState::inspecting || claim.owner!=this ||
            claim.sequence!=sequence_ || claim.scope.meter!=scope_.meter ||
            claim.scope.boot_id!=scope_.boot_id) return false;
        out=inspect_sized_history_file(file,scope_);
        state_=complete_history_inspection(out)?InspectionOwnerState::idle:
            InspectionOwnerState::faulted;
        return true;
    }

    InspectionOwnerState state() const { return state_; }

private:
    HistoryScope scope_{};
    std::uint64_t sequence_=0;
    InspectionOwnerState state_=InspectionOwnerState::disabled;
};

}
