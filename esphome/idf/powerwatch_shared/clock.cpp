#include "clock_service.hpp"

#include <ctime>

namespace powerwatch {
namespace {
// 2026-01-01 00:00 UTC. An earlier date means the clock is not set yet.
constexpr std::time_t earliest_valid = 1767225600;
}  // namespace

// ESPHome sets the system clock over SNTP, so checking the date is enough.
bool clock_plausible() { return std::time(nullptr) >= earliest_valid; }
}  // namespace powerwatch
