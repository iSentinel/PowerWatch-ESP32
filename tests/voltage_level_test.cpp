#include "voltage_level.hpp"
#include <cassert>
#include <cstdio>
#include <limits>

using powerwatch::VoltageLevel;
using powerwatch::VoltageLimits;
using powerwatch::voltage_level;

int main() {
    // Band edges with the default 30 / 207 / 253 V limits.
    assert(voltage_level(0.0F, true) == VoltageLevel::absent);
    assert(voltage_level(29.9F, true) == VoltageLevel::absent);
    assert(voltage_level(30.0F, true) == VoltageLevel::low);
    assert(voltage_level(206.9F, true) == VoltageLevel::low);
    assert(voltage_level(207.0F, true) == VoltageLevel::normal);
    assert(voltage_level(230.0F, true) == VoltageLevel::normal);
    assert(voltage_level(253.0F, true) == VoltageLevel::normal);
    assert(voltage_level(253.1F, true) == VoltageLevel::high);
    // No reading or a broken one is never treated as zero volts.
    assert(voltage_level(0.0F, false) == VoltageLevel::invalid);
    assert(voltage_level(-1.0F, true) == VoltageLevel::invalid);
    assert(voltage_level(std::numeric_limits<float>::quiet_NaN(), true) ==
           VoltageLevel::invalid);
    assert(voltage_level(std::numeric_limits<float>::infinity(), true) ==
           VoltageLevel::invalid);
    // Custom limits, and limits that are not strictly increasing.
    const VoltageLimits narrow{50.0F, 220.0F, 240.0F};
    assert(voltage_level(215.0F, true, narrow) == VoltageLevel::low);
    assert(voltage_level(245.0F, true, narrow) == VoltageLevel::high);
    assert(!(VoltageLimits{30.0F, 253.0F, 207.0F}.valid()));
    assert(!(VoltageLimits{207.0F, 207.0F, 253.0F}.valid()));
    const VoltageLimits reversed{30.0F, 253.0F, 207.0F};
    assert(voltage_level(230.0F, true, reversed) == VoltageLevel::invalid);
    std::puts("Voltage level: PASS (17 cases)");
}
