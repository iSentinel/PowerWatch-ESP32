#pragma once
#include <array>
#include <cstddef>
#include <cstdint>

namespace powerwatch::schedule {
enum class Provider : std::uint8_t { none, yasno, dtek };
enum class Slot : std::uint8_t { unknown, scheduled_on, scheduled_off, possible_off };
enum class Mode : std::uint8_t { unknown, scheduled, emergency };
struct Scope {
    Provider provider=Provider::none;
    // Local provisioning identity: must map to the exact provider region
    // and address/group; not a public provider ID or personal address.
    std::uint64_t location=0;
    bool operator==(const Scope& b) const {
        return provider==b.provider && location==b.location;
    }
};
struct Interval {
    std::int64_t begin=0,end=0; // UTC epoch seconds, half-open [begin,end).
    Slot slot=Slot::unknown;
};
constexpr std::size_t max_intervals=96;
constexpr std::int64_t max_horizon_s=72*3600;
constexpr std::uint64_t refresh_age_ms=15*60*1000;
struct Feed {
    Scope scope{};
    Mode mode=Mode::unknown;
    std::int64_t published=0,valid_from=0,valid_until=0;
    const Interval* intervals=nullptr;
    std::size_t count=0;
};
struct Clock {
    std::int64_t epoch=0;
    std::uint64_t monotonic_ms=0;
    bool trusted=false; // supplied by independent qualified clock owner
};
struct Schedule {
    Scope scope{};
    Mode mode=Mode::unknown;
    std::int64_t published=0,valid_from=0,valid_until=0;
    Clock received{};
    std::array<Interval,max_intervals> intervals{};
    std::size_t count=0;
};
struct Projection {
    Mode mode=Mode::unknown;
    Slot slot=Slot::unknown;
    // End of the current known interval, not an observed switching time.
    std::int64_t interval_end=0;
};
// Rolling 24 elapsed hours, not a local calendar day.
enum class Bucket : std::uint8_t { unknown, planned_on, planned_off, possible_off, mixed };
constexpr std::size_t timeline_buckets=48;
constexpr std::int64_t bucket_seconds=1800;
struct Timeline {
    Mode mode=Mode::unknown;
    std::int64_t start=0;
    std::array<Bucket,timeline_buckets> slots{};
};
bool valid_scope(Scope scope);
bool normalize(const Feed& feed,Scope expected,Clock received,Schedule& out);
Projection project(const Schedule& schedule,Scope expected,Clock now);
Timeline project_timeline(const Schedule& schedule,Scope expected,Clock now);
}
