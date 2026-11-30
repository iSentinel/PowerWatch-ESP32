#pragma once
#include "icmp_packet.hpp"
#include "measurement_runtime.hpp"

namespace powerwatch {
struct BoundMeasurement {
    IPv4 target{};
    MeasurementSnapshot snapshot{};
};
}
