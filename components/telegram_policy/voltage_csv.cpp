#include "voltage_csv.hpp"
#include "kyiv_time.hpp"
#include "text_writer.hpp"
#include <array>

namespace powerwatch {
namespace {
// The table has only digits, spaces and the signs ",.:-", so this line never
// appears inside of it.
#define CSV_BOUNDARY "PowerWatch-CSV-5b1e8d20"
constexpr char content_type[] = "multipart/form-data; boundary=" CSV_BOUNDARY;
constexpr char table_start[] =
    "\r\n--" CSV_BOUNDARY "\r\n"
    "Content-Disposition: form-data; name=\"document\"; filename=\"voltage.csv\"\r\n"
    "Content-Type: text/csv\r\n\r\n"
    "timestamp,time_kyiv,l1_v,l2_v,l3_v\r\n";
constexpr char body_end[] = "\r\n--" CSV_BOUNDARY "--\r\n";

bool write_text(std::string_view text, BotSink sink, void* context) {
    return !text.empty() &&
           sink(context, reinterpret_cast<const std::uint8_t*>(text.data()), text.size());
}

// One point: its start and the voltage of three phases. No reading: empty cell.
bool write_row(std::int64_t time, const graphics::VoltageSample& sample, BotSink sink,
               void* context) {
    schedule::KyivLocal local{};
    if (!schedule::utc_to_kyiv(time, local)) return false;
    std::array<char, 96> buffer{};
    TextWriter row(buffer.data(), buffer.size());
    row.add("%lld,%04u-%02u-%02u %02u:%02u", static_cast<long long>(time), local.year, local.month,
            local.day, local.hour, local.minute);
    for (const unsigned value : sample) {
        if (value == graphics::missing_voltage) row.add(",");
        else row.add(",%u.%u", value / 10, value % 10);
    }
    row.add("\r\n");
    return write_text(row.view(), sink, context);
}

bool write_chat(std::int64_t chat, BotSink sink, void* context) {
    std::array<char, 128> buffer{};
    TextWriter text(buffer.data(), buffer.size());
    text.add("--" CSV_BOUNDARY "\r\nContent-Disposition: form-data; name=\"chat_id\"\r\n\r\n%lld",
             static_cast<long long>(chat));
    return write_text(text.view(), sink, context);
}

bool write_message(const void* source, BotSink sink, void* context) {
    const auto& [chat, csv] = *static_cast<const CsvMessage*>(source);
    if (!write_chat(chat, sink, context) || !write_text(table_start, sink, context)) return false;
    for (std::size_t i = 0; i < csv.report->count; ++i) {
        const auto time = csv.start + static_cast<std::int64_t>(i) * csv.report->point_minutes * 60;
        if (!write_row(time, csv.report->samples[i], sink, context)) return false;
    }
    return write_text(body_end, sink, context);
}

bool count_bytes(void* total, const std::uint8_t*, std::size_t size) {
    *static_cast<std::size_t*>(total) += size;
    return true;
}
}  // namespace

VoltageCsv voltage_table(VoltageDay& day, std::int64_t now) {
    return {day.chart(now), VoltageDay::first_point(now)};
}

bool make_csv_upload(const CsvMessage& message, BotUpload& out) {
    out = {};
    const auto* report = message.csv.report;
    if (message.chat <= 0 || !report || !report->samples || report->point_minutes <= 0) return false;
    std::size_t size = 0;
    if (!write_message(&message, count_bytes, &size)) return false;
    out = {"sendDocument", content_type, size, write_message, &message};
    return true;
}
}  // namespace powerwatch
