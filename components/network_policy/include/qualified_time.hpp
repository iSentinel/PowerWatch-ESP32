#pragma once
#include "clock_policy.hpp"

namespace powerwatch {
struct TimeAuthority {
    std::uint64_t source=0,revision=0;
    bool operator==(const TimeAuthority& other) const {
        return source==other.source && revision==other.revision;
    }
};
struct TimeReading {
    std::int64_t epoch=0;
    std::uint64_t monotonic_ms=0;
};
struct TimeCheck {
    TimeAuthority authority{};
    TimeReading local{};
    bool authorized=false;
};
// The independent time owner verifies authenticity and associates the
// external UTC estimate with the same local monotonic instant.
struct TimeEvidence {
    TimeAuthority authority{};
    std::uint64_t sequence=0;
    TimeReading estimate{};
    std::uint32_t uncertainty_ms=0;
    bool verified=false;
};
// Boot-local, single owner. This policy never authenticates a source,
// sets system time, or promotes unauthenticated SNTP to trusted time.
class QualifiedTime {
public:
    static constexpr std::uint64_t max_age_ms=300000;
    static constexpr std::uint32_t max_uncertainty_ms=1000;
    static constexpr std::int64_t max_error_s=2;
    explicit QualifiedTime(TimeAuthority expected):expected_(expected) {}
    QualifiedTime(const QualifiedTime&)=delete;
    QualifiedTime& operator=(const QualifiedTime&)=delete;

    bool observe(TimeEvidence evidence,TimeCheck now) {
        visible_=false;
        if(!advance(now.local.monotonic_ms) || !authorized(now) ||
           !evidence.verified || !(evidence.authority==expected_) ||
           !evidence.sequence || evidence.sequence<=sequence_ ||
           evidence.estimate.monotonic_ms!=now.local.monotonic_ms ||
           evidence.uncertainty_ms>max_uncertainty_ms ||
           !in_range(evidence.estimate.epoch) || !in_range(now.local.epoch))
            return false;
        const auto delta=now.local.epoch-evidence.estimate.epoch;
        if(delta < -max_error_s || delta > max_error_s) return false;
        sequence_=evidence.sequence;
        anchor_=evidence.estimate;
        visible_=true;
        return true;
    }
    bool trusted(TimeCheck now) {
        if(!advance(now.local.monotonic_ms) || !visible_ ||
           !authorized(now) || !in_range(now.local.epoch) ||
           now.local.monotonic_ms-anchor_.monotonic_ms>=max_age_ms) {
            visible_=false; return false;
        }
        const auto expected=anchor_.epoch+static_cast<std::int64_t>(
            (now.local.monotonic_ms-anchor_.monotonic_ms)/1000);
        const auto delta=now.local.epoch-expected;
        if(delta < -max_error_s || delta > max_error_s) {
            visible_=false; return false;
        }
        return true;
    }
    void invalidate() { visible_=false; }
private:
    bool authorized(TimeCheck check) const {
        return expected_.source && expected_.revision && check.authorized &&
            check.authority==expected_;
    }
    bool advance(std::uint64_t now) {
        if(locked_) return false;
        if(seen_ && now<last_ms_) {
            locked_=true; visible_=false; return false;
        }
        seen_=true; last_ms_=now; return true;
    }
    static bool in_range(std::int64_t epoch) {
        return epoch>=ClockPolicy::earliest && epoch<ClockPolicy::latest;
    }
    const TimeAuthority expected_;
    TimeReading anchor_{};
    std::uint64_t sequence_=0,last_ms_=0;
    bool visible_=false,seen_=false,locked_=false;
};
}
