#pragma once
#include "device_status.hpp"
#include <atomic>

namespace powerwatch::management {
// One publishing owner, potentially multiple readers. No waits, heap,
// or callbacks while holding the lease. Contention means unavailable.
class StatusSnapshot {
public:
    static constexpr std::uint64_t max_age_ms=1000;
    StatusSnapshot()=default;
    StatusSnapshot(const StatusSnapshot&)=delete;
    StatusSnapshot& operator=(const StatusSnapshot&)=delete;
    bool publish(const DeviceStatus& status);
    bool read(std::uint64_t now,DeviceStatus& out);
    // The publishing owner must check the result and retry invalidation
    // if contended. No stale-data availability guarantee on failure.
    bool invalidate();
private:
    class Lease {
    public:
        explicit Lease(std::atomic_flag& flag):flag_(flag),
            acquired_(!flag_.test_and_set(std::memory_order_acquire)) {}
        ~Lease() { if(acquired_) flag_.clear(std::memory_order_release); }
        Lease(const Lease&)=delete;
        Lease& operator=(const Lease&)=delete;
        explicit operator bool() const { return acquired_; }
    private:
        std::atomic_flag& flag_;
        bool acquired_;
    };
    std::atomic_flag flag_=ATOMIC_FLAG_INIT;
    DeviceStatus latest_{};
    std::uint64_t last_ms_=0;
    bool seen_=false,visible_=false,locked_=false;
};
}
