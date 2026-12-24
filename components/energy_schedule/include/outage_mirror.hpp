#pragma once
#include "outage_plan.hpp"

namespace powerwatch::schedule {
// Reads the public copy of the DTEK Kyiv schedule, the same file that
// Shelly Voltage Telegram uses:
// https://github.com/Baskerville42/outage-data-ua (data/kyiv.json).
//
// The file is about 300 KB and holds every group, so it is not stored. It is
// read piece by piece, and only the days of one group are kept.
class OutageMirrorParser {
public:
    // group: the number after "GPV", for example "1.1".
    explicit OutageMirrorParser(std::string_view group);

    // Takes the next piece of the file. False: not valid, stop reading.
    bool feed(const char* data, std::size_t size);

    // Call after the last piece. False when the file is not complete, its
    // source reports an error, or the group has no full day.
    bool finish(OutagePlan& out) const;

private:
    static constexpr std::size_t max_depth = 8;
    using Key = std::array<char, 24>;
    enum class State { value, text, escape, word };

    void step(char c);
    void step_value(char c);
    void open(bool object);
    void close(bool object);
    void end_text();
    void end_word();
    void append(char c);
    void take_value(std::string_view value);
    bool take_slot(std::string_view value);
    PlanDay* day_of(std::string_view epoch);
    std::string_view key(std::size_t level) const { return keys_[level].data(); }

    Key group_{};
    std::array<Key, max_depth> keys_{};     // names that lead to this place
    std::array<bool, max_depth> object_{};  // {...} or [...] at each level
    std::array<char, 512> token_{};         // text or word being read
    std::size_t length_ = 0;
    std::size_t depth_ = 0;
    State state_ = State::value;
    bool want_key_ = false;  // the next text is a name, not a value
    bool complete_ = false;  // the outer object was closed
    bool failed_ = false;

    OutagePlan plan_{};
    std::array<std::uint32_t, 3> hours_{};  // one bit per hour read, for each day
    bool region_ok_ = false, source_ok_ = false, parsed_ok_ = false, schema_ok_ = false;
};
}  // namespace powerwatch::schedule
