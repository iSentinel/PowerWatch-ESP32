#pragma once
#include "device_status.hpp"
#include <string_view>

namespace powerwatch::ha {
constexpr unsigned expire_after_s=10;
struct Message {
    std::array<char,128> topic{};
    std::array<char,768> payload{};
    bool retain=false;
};
// ID is an independently provisioned opaque 16-digit lower-case hex value.
// No transport, network identity, subscription or control surface.
bool voltage_discovery(std::string_view id,unsigned phase,Message& out);
bool voltage_state(std::string_view id,unsigned phase,
                   const management::DeviceStatus& status,std::uint64_t now,Message& out);
}
