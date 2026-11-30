#pragma once
#include "icmp_packet.hpp"
#include "ping_policy.hpp"
#include <atomic>

namespace powerwatch {
struct ProbeResult {
    PingSample sample = PingSample::local_error;
    bool cleanup_ok = true;
};

// Exclusive owner, one bounded private IPv4 echo, no DNS or public targets.
// Caller must exclude subnet broadcasts and enforce probe cadence.
ProbeResult probe_icmp(const IPv4& target, bool opt_in,
                       const std::atomic_bool& cancel);
}
