#pragma once
#include "history_inspection_owner.hpp"
#include <mutex>

namespace powerwatch {

// Read-only host model. All calls through one instance are serialized.
// The caller still owns each FILE and excludes unrelated file users.
enum class ReadCoordination { busy, unavailable, completed };

class HistoryReadCoordinator {
public:
    bool enable(const HistoryScope& scope) {
        std::unique_lock<std::mutex> lock(mutex_,std::try_to_lock);
        return lock.owns_lock() && owner_.enable(scope);
    }

    bool disable() {
        std::unique_lock<std::mutex> lock(mutex_,std::try_to_lock);
        return lock.owns_lock() && owner_.disable();
    }

    ReadCoordination inspect(std::FILE* file,SizedHistoryInspection& out) {
        out={};
        std::unique_lock<std::mutex> lock(mutex_,std::try_to_lock);
        if (!lock.owns_lock()) return ReadCoordination::busy;
        HistoryInspectionOwner::Claim claim{};
        if (!owner_.begin(claim)) return ReadCoordination::unavailable;
        if (!owner_.inspect(claim,file,out))
            return ReadCoordination::unavailable;
        return ReadCoordination::completed;
    }

private:
    std::mutex mutex_;
    HistoryInspectionOwner owner_;
};

}
