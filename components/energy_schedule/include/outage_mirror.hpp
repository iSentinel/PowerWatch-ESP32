#pragma once
#include "json_stream.hpp"
#include "outage_plan.hpp"

namespace powerwatch::schedule {
// Reads the public copy of the DTEK Kyiv schedule, the same file that
// Shelly Voltage Telegram uses:
// https://github.com/uapowerguardkit/outage-data-ua (data/kyiv.json).
//
// The file is about 300 KB and holds every group, so it is not stored. It is
// read piece by piece with feed(), and only the days of one group are kept.
class OutageMirrorParser : public JsonStream {
public:
    // group: the number after "GPV", for example "1.1".
    explicit OutageMirrorParser(std::string_view group);

    // Call after the last piece. Writes the plan and returns true only when
    // the file is complete, its source reports no error, and every day of
    // the group has all 24 hours, each of them once.
    bool finish(OutagePlan& out) const;

private:
    // Fields that must be in the file exactly once.
    enum Field : unsigned { region = 1, status = 2, status_ok = 4, schema = 8, notice = 16, all = 31 };

    bool on_value(JsonKind kind, std::string_view value) override;
    bool take_field(std::string_view parent, std::string_view field, JsonKind kind,
                    std::string_view value);
    bool take_slot(std::string_view value);
    PlanDay* day_of(std::string_view epoch);
    bool once(Field field);

    std::array<char, 24> group_{};  // empty when the given group is not valid
    unsigned fields_ = 0;           // fields already read
    OutagePlan plan_{};
    std::array<std::uint32_t, 3> hours_{};  // one bit per hour read, for each day
};
}  // namespace powerwatch::schedule
