#include "outage_journal.hpp"
#include <algorithm>

namespace powerwatch {
namespace {
constexpr std::uint32_t version = 1;
constexpr std::int64_t latest = UINT32_MAX;  // the year 2106
}  // namespace

bool OutageJournal::update(MainsState state, std::int64_t since, std::int64_t now) {
    if (state == MainsState::unknown || now <= 0 || now > latest) return false;
    const auto at = static_cast<std::uint32_t>(since > 0 && since < now ? since : now);
    const bool first = !started_;
    if (first) started_ = at;
    const bool off = state == MainsState::absent;
    if (off == open()) return first;
    if (off) begin_outage(at);
    // The clock may have been corrected, so an end is always after the start.
    else outages_[count_ - 1].end = std::max(at, outages_[count_ - 1].begin + 1);
    return true;
}

void OutageJournal::begin_outage(std::uint32_t at) {
    if (count_ == capacity) {
        // Without the oldest outage the journal is complete only after it.
        started_ = outages_[0].end;
        std::copy(outages_.begin() + 1, outages_.end(), outages_.begin());
        --count_;
    }
    if (count_) at = std::max(at, outages_[count_ - 1].end);
    outages_[count_++] = {at, 0};
}

OutageTotal OutageJournal::total(std::int64_t from, std::int64_t to, std::int64_t now) const {
    OutageTotal out{};
    for (std::size_t i = 0; i < count_; ++i) {
        const std::int64_t end = outages_[i].end ? outages_[i].end : now;
        const auto seconds = std::min(end, to) - std::max<std::int64_t>(outages_[i].begin, from);
        if (seconds <= 0) continue;
        out.seconds += seconds;
        ++out.count;
    }
    return out;
}

OutageJournal::Record OutageJournal::record() const {
    Record out{version, started_, static_cast<std::uint32_t>(count_)};
    for (std::size_t i = 0; i < count_; ++i) {
        out[3 + 2 * i] = outages_[i].begin;
        out[4 + 2 * i] = outages_[i].end;
    }
    return out;
}

bool OutageJournal::restore(const Record& record) {
    if (record[0] != version || !record[1] || record[2] > capacity) return false;
    OutageJournal next;
    next.started_ = record[1];
    next.count_ = record[2];
    std::uint32_t previous = 1;
    for (std::size_t i = 0; i < next.count_; ++i) {
        const Outage outage{record[3 + 2 * i], record[4 + 2 * i]};
        const bool goes_on = !outage.end && i + 1 == next.count_;
        if (outage.begin < previous || (!goes_on && outage.end <= outage.begin)) return false;
        previous = outage.end;
        next.outages_[i] = outage;
    }
    *this = next;
    return true;
}
}  // namespace powerwatch
