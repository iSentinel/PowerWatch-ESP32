#pragma once
#include "external_time_sample.hpp"
#include <atomic>

namespace powerwatch {
// One boot-local authority, shared by readers and a single evidence producer.
// Reader fills a coherent, currently authorized TimeCheck while held.
// Reader must be bounded, nonblocking and must not perform network I/O.
class QualifiedClockOwner {
public:
    explicit QualifiedClockOwner(TimeAuthority expected,bool opt_in=false)
        : clock_(expected),enabled_(opt_in && expected.source && expected.revision) {}
    QualifiedClockOwner(const QualifiedClockOwner&)=delete;
    QualifiedClockOwner& operator=(const QualifiedClockOwner&)=delete;

    template<class Reader>
    bool observe(const TimeEvidence& evidence,Reader&& read) {
        if (!available()) return false;
        Guard guard(busy_);
        if (!guard || !available()) return false;
        TimeCheck now{};
        if (!read(now) || !available()) {
            clock_.invalidate();
            return false;
        }
        return clock_.observe(evidence,now) && available();
    }

    // Capture once and align while holding the same nonblocking guard.
    // The producer is responsible for authenticating the source sample.
    template<class Reader>
    bool observe_sample(const ExternalTimeSample& sample,Reader&& read) {
        if (!available()) return false;
        Guard guard(busy_);
        if (!guard || !available()) return false;
        TimeCheck now{};
        TimeEvidence aligned{};
        if (!read(now) || !available() ||
            !align_time_evidence(sample,now,aligned)) {
            clock_.invalidate();
            return false;
        }
        return clock_.observe(aligned,now) && available();
    }

    template<class Reader>
    bool trusted(Reader&& read) {
        if (!available()) return false;
        Guard guard(busy_);
        if (!guard || !available()) return false;
        TimeCheck now{};
        if (!read(now) || !available()) {
            clock_.invalidate();
            return false;
        }
        return clock_.trusted(now) && available();
    }

    // Terminal revocation is independent of the guard; no spin or reset.
    void revoke() { revoked_.store(true); }
    bool revoked() const { return revoked_.load(); }
private:
    class Guard {
    public:
        explicit Guard(std::atomic_flag& flag) : flag_(flag),
            acquired_(!flag_.test_and_set(std::memory_order_acquire)) {}
        ~Guard() { if (acquired_) flag_.clear(std::memory_order_release); }
        Guard(const Guard&)=delete;
        Guard& operator=(const Guard&)=delete;
        explicit operator bool() const { return acquired_; }
    private:
        std::atomic_flag& flag_;
        bool acquired_;
    };
    bool available() const { return enabled_ && !revoked_.load(); }
    QualifiedTime clock_;
    const bool enabled_;
    std::atomic_flag busy_=ATOMIC_FLAG_INIT;
    std::atomic_bool revoked_{false};
};
}
