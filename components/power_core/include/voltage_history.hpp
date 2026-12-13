#pragma once

#include "power_state.hpp"
#include <array>
#include <cmath>
#include <cstddef>

namespace powerwatch {

// Boot-local history only. Invalid/missing phases have a clear mask bit.
// A zero decivolt reading with its bit set is a measured zero.
struct HistoryReading {
    std::uint64_t observed_ms=0;
    std::array<std::uint16_t,3> decivolts{};
    std::uint8_t valid_mask=0;
};

// The caller supplies a qualified observation from a single source.
// No connectivity inference, clock synchronization or event generation.
inline bool history_reading(const Observation& sample,std::uint64_t now,
                            HistoryReading& output) {
    output={};
    if (!sample.received || now<sample.observed_ms ||
        now-sample.observed_ms>4000) return false;
    HistoryReading row{};
    row.observed_ms=sample.observed_ms;
    for (std::size_t i=0;i<sample.phases.size();++i) {
        const auto& phase=sample.phases[i];
        if (!phase.valid) continue;
        if (!std::isfinite(phase.volts) || phase.volts<0 || phase.volts>400)
            return false;
        row.decivolts[i]=static_cast<std::uint16_t>(std::lround(phase.volts*10));
        row.valid_mask|=static_cast<std::uint8_t>(1U<<i);
    }
    if (!row.valid_mask) return false;
    output=row;
    return true;
}

// Fixed allocation, single owner, no disk writes or dynamic allocation.
// Capacity is a record bound, not a guaranteed duration of history.
template<std::size_t Capacity=120>
class VoltageHistory {
    static_assert(Capacity>0 && Capacity<=120,"history capacity out of range");
public:
    bool append(const Observation& sample,std::uint64_t now) {
        HistoryReading row{};
        if (!history_reading(sample,now,row)) return false;
        if (count_ && row.observed_ms<=rows_[(head_+Capacity-1)%Capacity].observed_ms)
            return false;
        rows_[head_]=row;
        head_=(head_+1)%Capacity;
        if (count_<Capacity) ++count_;
        return true;
    }

    std::size_t size() const { return count_; }

    // Oldest first. Copy rather than exposing a mutable ring reference.
    bool at(std::size_t index,HistoryReading& out) const {
        out={};
        if (index>=count_) return false;
        out=rows_[(head_+Capacity-count_+index)%Capacity];
        return true;
    }

private:
    std::array<HistoryReading,Capacity> rows_{};
    std::size_t head_=0,count_=0;
};

}
