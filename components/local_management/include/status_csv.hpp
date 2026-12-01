#pragma once
#include "device_status.hpp"
#include <cstddef>

namespace powerwatch::management {
constexpr std::size_t status_csv_capacity=768;
// Header and one diagnostic row, ASCII RFC-style CSV with CRLF.
// Empty numeric fields denote unavailable values. No history or storage.
std::size_t status_csv(const DeviceStatus& status,char* output,std::size_t capacity);
}
