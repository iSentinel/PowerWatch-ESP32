#pragma once
#include <array>
#include <cstdint>
#include <string_view>

namespace powerwatch {
// State of the board itself, for the answer to /device.
struct DeviceFacts {
    std::uint64_t uptime_s = 0;
    const char* start_reason = "";  // why the board started, in Ukrainian
    int wifi_dbm = 0;               // 0: not known
    std::uint32_t memory_free = 0, memory_lowest = 0;  // bytes
    std::uint32_t stack_lowest = 0;  // unused stack of the Telegram task, bytes
};
using DeviceText = std::array<char, 384>;
std::string_view device_report(const DeviceFacts& facts, DeviceText& out);
}  // namespace powerwatch
