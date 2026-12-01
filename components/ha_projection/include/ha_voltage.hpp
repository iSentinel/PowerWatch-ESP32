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
// Shared device availability, distinct from individual phase quality.
bool availability(std::string_view id,bool online,Message& out);
bool voltage_discovery(std::string_view id,unsigned phase,Message& out);
bool voltage_state(std::string_view id,unsigned phase,
                   const management::DeviceStatus& status,std::uint64_t now,Message& out);
enum class StartupItem : unsigned { offline, discovery_l1, discovery_l2,
    discovery_l3, state_l1, state_l2, state_l3, online };
constexpr unsigned startup_items=8;
// Pure ordered plan, no transport or acknowledgement handling.
bool startup_message(std::string_view id,StartupItem item,
    const management::DeviceStatus& status,std::uint64_t now,Message& out);
}
