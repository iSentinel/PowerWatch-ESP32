#pragma once
#include <array>
#include <cstdint>

namespace powerwatch {

// Advisory policy only. Confirmed snapshots are supplied by the caller.
// Never use this to authorize a send, retry or event acknowledgement.
enum class PeriodicQuality : std::uint8_t {
    unknown, normal, warning_low, warning_high, critical_low, critical_high
};

struct CadencePhase {
    std::uint16_t decivolts=0;
    PeriodicQuality quality=PeriodicQuality::unknown;
    bool fresh=false;
};

using CadenceSnapshot=std::array<CadencePhase,3>;

constexpr bool valid_cadence_phase(const CadencePhase& p) {
    return p.fresh && p.decivolts<=4000 &&
           p.quality>=PeriodicQuality::normal &&
           p.quality<=PeriodicQuality::critical_high;
}

constexpr std::uint64_t phase_cadence_ms(const CadencePhase& previous,
                                         const CadencePhase& current) {
    const bool old_live=valid_cadence_phase(previous);
    const bool new_live=valid_cadence_phase(current);
    if (old_live!=new_live) return 10000;
    if (!new_live) return 60000;
    if (previous.quality!=current.quality) return 10000;
    const auto delta=previous.decivolts>current.decivolts
        ? previous.decivolts-current.decivolts
        : current.decivolts-previous.decivolts;
    return delta>=50 ? 10000 : delta>=20 ? 15000 : 60000;
}

constexpr std::uint64_t desired_periodic_ms(const CadenceSnapshot& previous,
    const CadenceSnapshot& current,bool enabled,std::uint64_t stable_ms) {
    if (!enabled) return stable_ms;
    auto result=stable_ms>60000 ? stable_ms : 60000;
    for (std::size_t i=0;i<current.size();++i) {
        const auto phase=phase_cadence_ms(previous[i],current[i]);
        if (phase<60000 && phase<result) result=phase;
    }
    return result;
}

// A caller may impose a stricter durable retry deadline. The existing
// ESP32 delivery gate remains 60s; this function cannot relax that floor.
constexpr bool periodic_due(std::uint64_t acknowledged_ms,std::uint64_t now,
    std::uint64_t desired_ms,std::uint64_t minimum_ms,
    std::uint64_t retry_due_ms,bool admitted,bool uncertain) {
    if (!admitted || uncertain || now<acknowledged_ms || now<retry_due_ms)
        return false;
    const auto floor=minimum_ms>60000 ? minimum_ms : 60000;
    const auto interval=desired_ms>floor ? desired_ms : floor;
    return now-acknowledged_ms>=interval;
}

}
