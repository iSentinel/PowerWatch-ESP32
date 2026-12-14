#pragma once
#include <cmath>

namespace powerwatch {

// Quality band of one measured phase voltage.
enum class VoltageLevel { invalid, absent, low, normal, high };

// Limits in volts. The defaults match SVT (WARNING_LOW_V / WARNING_HIGH_V):
// 230 V +/- 10 % as in EN 50160. Below "absent" the phase has no supply.
struct VoltageLimits {
    float absent = 30.0F;
    float low = 207.0F;
    float high = 253.0F;

    // Limits must be finite and strictly increasing.
    bool valid() const {
        return std::isfinite(absent) && std::isfinite(low) && std::isfinite(high) &&
               absent >= 0.0F && absent < low && low < high;
    }
};

// Pure classification of one reading. A missing or broken reading is
// "invalid", never "absent": no answer is not the same as zero volts.
inline VoltageLevel voltage_level(float volts, bool measured, const VoltageLimits& limits = {}) {
    if (!measured || !std::isfinite(volts) || volts < 0.0F || !limits.valid())
        return VoltageLevel::invalid;
    if (volts < limits.absent) return VoltageLevel::absent;
    if (volts < limits.low) return VoltageLevel::low;
    if (volts > limits.high) return VoltageLevel::high;
    return VoltageLevel::normal;
}

}  // namespace powerwatch
