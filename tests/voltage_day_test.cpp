// Host test for the 24-hour voltage chart: averages, gaps, old points, the
// clock under the chart and its scale.
#include "kyiv_time.hpp"
#include "voltage_csv.hpp"
#include "voltage_day.hpp"
#include <cassert>
#include <cstdio>
#include <limits>
#include <string>
using namespace powerwatch;
using graphics::missing_voltage;

namespace {
constexpr std::int64_t point_s = VoltageDay::point_s;
constexpr std::size_t last = VoltageDay::points - 1;
// 2026-12-24 12:00 in Kyiv, also the start of a point.
constexpr std::int64_t noon = 1798106400;
std::uint64_t reading_ms = 0;

Observation reading(float l1, float l2 = 230, float l3 = 230) {
    return {{{{l1, true}, {l2, true}, {l3, true}}}, ++reading_ms, true};
}

void averages() {
    VoltageDay day;
    assert(!day.chart(noon) && !day.chart(0));
    day.add({}, noon);              // no reading
    day.add(reading(230), 0);       // no clock
    assert(!day.chart(noon));
    const auto first = reading(220);
    day.add(first, noon);
    day.add(first, noon + 1);       // the same reading again
    day.add(reading(230), noon + 5);
    const auto* chart = day.chart(noon + 10);
    assert(chart && chart->count == VoltageDay::points && graphics::valid_voltage_report(*chart));
    assert(chart->samples[last][0] == 2250 && chart->samples[last][1] == 2300);
    assert(chart->samples[last - 1][0] == missing_voltage);
    assert(chart->start_minute == 12 * 60 + 12 && chart->point_minutes == 12);  // yesterday 12:12
}

// A phase without a good value is left out, the others stay.
void bad_values() {
    VoltageDay day;
    auto bad = reading(401, std::numeric_limits<float>::quiet_NaN(), 0);
    day.add(bad, noon);
    const auto* chart = day.chart(noon);
    assert(chart->samples[last][0] == missing_voltage && chart->samples[last][1] == missing_voltage);
    assert(chart->samples[last][2] == 0);
}

void old_points() {
    VoltageDay day;
    day.add(reading(230), noon);
    assert(day.chart(noon + 119 * point_s)->samples[0][0] == 2300);
    assert(!day.chart(noon + 120 * point_s));
    // A new day uses the place of an old point without mixing them.
    day.add(reading(240), noon + 120 * point_s);
    assert(day.chart(noon + 120 * point_s)->samples[last][0] == 2400);
}

// Wrong settings of the chart are refused.
void chart_settings() {
    VoltageDay day;
    day.add(reading(230), noon);
    const auto good = *day.chart(noon);
    const std::uint32_t times[2] = {0, 1};
    for (unsigned fault = 0; fault < 5; ++fault) {
        auto bad = good;
        if (fault == 0) bad.low = bad.high;
        if (fault == 1) bad.high = 4001;
        if (fault == 2) bad.start_minute = 24 * 60;
        if (fault == 3) bad.point_minutes = 0;
        if (fault == 4) { bad.count = 2; bad.elapsed_s = times; bad.max_gap_s = 1; }
        assert(!graphics::valid_voltage_report(bad));
    }
}

// Values outside of the scale are drawn at its edge, inside the panel.
void drawing() {
    graphics::VoltageSample samples[] = {{0, 2200, 2800}, {4000, 2200, 2800}};
    graphics::VoltageReport chart{samples, 2};
    chart.low = 1600;
    chart.high = 2800;
    chart.start_minute = 0;
    chart.point_minutes = 6 * 60;
    std::array<std::uint8_t, graphics::report_width> row{};
    constexpr std::uint8_t first_phase = 5;
    assert(graphics::render_voltage_row(&chart, 178, row.data(), row.size()));
    assert(row[116] == first_phase);
    assert(graphics::render_voltage_row(&chart, 114, row.data(), row.size()));
    assert(row[688] == first_phase);
}

// The body of /export: chat, header, a row for every point, empty cells.
bool collect(void* out, const std::uint8_t* data, std::size_t size) {
    static_cast<std::string*>(out)->append(reinterpret_cast<const char*>(data), size);
    return true;
}
bool refuse(void*, const std::uint8_t*, std::size_t) { return false; }

void table() {
    VoltageDay day;
    BotUpload upload;
    assert(!make_csv_upload({5, voltage_table(day, noon)}, upload));
    day.add(reading(220, 401, 9.9f), noon);
    const CsvMessage message{5, voltage_table(day, noon)};
    assert(make_csv_upload(message, upload) && upload.method == "sendDocument");
    std::string body;
    assert(upload.write(upload.source, collect, &body) && body.size() == upload.size);
    assert(body.find("name=\"chat_id\"\r\n\r\n5\r\n--") != body.npos);
    assert(body.find("timestamp,time_kyiv,l1_v,l2_v,l3_v\r\n"
                     "1798020720,2026-12-23 12:12,,,\r\n") != body.npos);
    assert(body.find("\r\n1798106400,2026-12-24 12:00,220.0,,9.9\r\n\r\n--") != body.npos);
    std::size_t rows = 0;
    for (auto at = body.find(",2026-"); at != body.npos; at = body.find(",2026-", at + 1)) ++rows;
    assert(rows == VoltageDay::points);
    assert(!upload.write(upload.source, refuse, nullptr));
    assert(!make_csv_upload({-5, message.csv}, upload) && !upload.write);  // not for a channel
}

// The reading of 12:00 keeps its time in the last second of its point and in
// the first second of the next one.
void table_at_boundary() {
    VoltageDay day;
    day.add(reading(220), noon);
    const std::int64_t next = noon + point_s;
    for (const auto now : {noon, next - 1, next, next + 1}) {
        const CsvMessage message{5, voltage_table(day, now)};
        BotUpload upload;
        std::string body;
        assert(make_csv_upload(message, upload) && upload.write(upload.source, collect, &body));
        assert(body.find("\r\n1798106400,2026-12-24 12:00,220.0,230.0,230.0\r\n") != body.npos);
        const bool new_point = body.find("\r\n1798107120,2026-12-24 12:12,,,\r\n") != body.npos;
        assert(new_point == (now >= next));
    }
}
}  // namespace

int main() {
    averages();
    bad_values();
    old_points();
    chart_settings();
    drawing();
    table();
    table_at_boundary();
    std::puts("Voltage chart of a day: PASS (averages, gaps, old points, clock, scale, table)");
}
