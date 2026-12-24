#pragma once
#include "bot_post.hpp"
#include "voltage_day.hpp"

namespace powerwatch {
// The points of the /chart picture as a table for the answer to /export.
struct VoltageCsv {
    const graphics::VoltageReport* report = nullptr;  // nullptr: no data yet
    std::int64_t start = 0;                           // time of the first point, UTC seconds
};

// The table that ends now. The points and their time use the same now, so the
// rows are right also when a new point begins at this moment.
VoltageCsv voltage_table(VoltageDay& day, std::int64_t now);

struct CsvMessage {
    std::int64_t chat = 0;
    VoltageCsv csv{};
};

// Request that sends the table as the file voltage.csv. The table is written
// while it is sent, so message must stay alive until then. False without data.
bool make_csv_upload(const CsvMessage& message, BotUpload& out);
}  // namespace powerwatch
