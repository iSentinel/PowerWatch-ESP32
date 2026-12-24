#pragma once
#include "power_state.hpp"
#include <array>
#include <cstddef>

namespace powerwatch {
// Time without power inside a period.
struct OutageTotal {
    std::int64_t seconds = 0;
    unsigned count = 0;  // outages that touch the period
};

// Remembers when the power went off and came back. "Off" means that all
// three phases are off. Times are UTC seconds. Pure logic without storage:
// save record() after every change and give it to restore() after a boot.
class OutageJournal {
public:
    // Enough for a week with nine outages a day. A new outage replaces the
    // oldest one.
    static constexpr std::size_t capacity = 64;
    // Version, start of the journal, number of outages, then the start and
    // the end of each. The end is 0 while the outage goes on.
    using Record = std::array<std::uint32_t, 3 + 2 * capacity>;

    // state, since: the confirmed power state and when it began (0: unknown).
    // now: the current time, 0 when the clock is not set.
    // Returns true when the journal has changed and must be saved.
    bool update(MainsState state, std::int64_t since, std::int64_t now);

    // Outages between two moments. The one that goes on lasts until now.
    OutageTotal total(std::int64_t from, std::int64_t to, std::int64_t now) const;

    // The journal knows nothing before this time. 0: it is still empty.
    std::int64_t started() const { return started_; }

    Record record() const;
    // False when the record is damaged; the journal then stays as it was.
    bool restore(const Record& record);

private:
    struct Outage {
        std::uint32_t begin = 0, end = 0;
    };
    bool open() const { return count_ && !outages_[count_ - 1].end; }
    void begin_outage(std::uint32_t at);

    std::array<Outage, capacity> outages_{};
    std::size_t count_ = 0;
    std::uint32_t started_ = 0;
};
}  // namespace powerwatch
