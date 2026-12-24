#include "device_report.hpp"
#include "text_writer.hpp"

namespace powerwatch {
std::string_view device_report(const DeviceFacts& facts, DeviceText& out) {
    const auto minutes = facts.uptime_s / 60;
    TextWriter text(out.data(), out.size());
    text.add("Плата працює %u дн %u год %u хв", static_cast<unsigned>(minutes / (24 * 60)),
             static_cast<unsigned>(minutes / 60 % 24), static_cast<unsigned>(minutes % 60));
    text.add("\nПричина запуску: %s", facts.start_reason);
    if (facts.wifi_dbm) text.add("\nWi-Fi: %d дБм", facts.wifi_dbm);
    text.add("\nВільна пам'ять: %u КБ, найменше було %u КБ",
             static_cast<unsigned>(facts.memory_free / 1024),
             static_cast<unsigned>(facts.memory_lowest / 1024));
    text.add("\nЗапас стека Telegram: %u байт", static_cast<unsigned>(facts.stack_lowest));
    return text.view();
}
}  // namespace powerwatch
