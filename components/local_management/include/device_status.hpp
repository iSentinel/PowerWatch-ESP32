#pragma once
#include "bound_measurement.hpp"
#include "schedule_cache.hpp"

namespace powerwatch::management {
enum class Supply { unknown, pending, present, partial, absent };
enum class Service { unknown, disabled, waiting, running, locked, stopped };
constexpr std::uint16_t no_voltage=0xffff;
struct ServiceSnapshot {
    Service telegram=Service::unknown,healthchecks=Service::unknown;
    std::uint64_t published_ms=0;
    bool available=false;
};
struct ResourceSnapshot {
    std::uint32_t internal_free=0,internal_min=0,internal_largest=0,psram_free=0;
    std::uint64_t published_ms=0;
    bool available=false;
};
struct DeviceStatus {
    std::uint64_t uptime_ms=0;
    bool network=false;
    Supply supply=Supply::unknown;
    std::array<std::uint16_t,3> voltage{no_voltage,no_voltage,no_voltage};
    Service telegram=Service::unknown,healthchecks=Service::unknown;
    ResourceSnapshot resources{};
    schedule::Mode forecast_mode=schedule::Mode::unknown;
    schedule::Slot forecast_slot=schedule::Slot::unknown;
    std::int64_t forecast_interval_end=0;
};
// Synchronous read-only projection; caller owns coherent snapshots,
// qualified network admission and the optional schedule cache.
DeviceStatus device_status(const IPv4& expected,const BoundMeasurement& meter,
    bool network,std::uint64_t now,ServiceSnapshot services,ResourceSnapshot resources,
    schedule::ScheduleCache* cache,schedule::Clock clock);
}
