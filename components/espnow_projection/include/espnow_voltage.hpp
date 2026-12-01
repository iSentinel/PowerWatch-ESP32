#pragma once
#include "device_status.hpp"
#include <cstddef>

namespace powerwatch::espnow {
// Proposed read-only diagnostic payload. No radio or authentication.
constexpr std::size_t voltage_frame_size=40;
using VoltageFrame=std::array<std::uint8_t,voltage_frame_size>;
struct VoltageRecord {
    std::uint64_t source=0,boot=0,sequence=0;
    std::array<std::uint16_t,3> voltage{
        management::no_voltage,management::no_voltage,management::no_voltage};
};
bool encode(const VoltageRecord& record,VoltageFrame& out);
bool decode(const std::uint8_t* data,std::size_t size,VoltageRecord& out);
bool project(std::uint64_t source,std::uint64_t boot,std::uint64_t sequence,
             const management::DeviceStatus& status,std::uint64_t now,
             VoltageFrame& out);
}
