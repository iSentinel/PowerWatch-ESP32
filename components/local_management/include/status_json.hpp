#pragma once
#include "device_status.hpp"
#include <cstddef>

namespace powerwatch::management {
constexpr std::size_t status_json_capacity=768;
// Serializes only fixed keys, whitelisted states and numeric values.
// Returns zero on invalid arguments or insufficient capacity.
std::size_t status_json(const DeviceStatus& status,char* output,std::size_t capacity);
}
