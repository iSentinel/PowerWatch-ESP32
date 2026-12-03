#pragma once
#include "icmp_packet.hpp"
#include "ping_policy.hpp"
#include <limits>

namespace powerwatch {
struct PairedPingSnapshot {
    IPv4 meter{}, reference{};
    PingState meter_state = PingState::unknown;
    PingState reference_state = PingState::unknown;
    std::uint64_t observed_ms = 0;
    bool locked = false;
};

inline bool pair_valid(const IPv4& meter, const IPv4& reference) {
    return private_target(meter) && private_target(reference) && meter != reference;
}

inline PairedPingSnapshot fresh_pair(PairedPingSnapshot s, std::uint64_t now,
                                     bool admitted) {
    if (!admitted || s.locked || !pair_valid(s.meter,s.reference) ||
        now < s.observed_ms || now-s.observed_ms > 3000) {
        s.meter_state = s.reference_state = PingState::unknown;
    }
    return s;
}

class PairedPing {
public:
    PairedPing(IPv4 meter, IPv4 reference) : meter_(meter), reference_(reference) {}
    bool begin(std::uint64_t now, bool admitted) {
        if (locked_) return false;
        if (now < last_) return lock_clock();
        if (active_) return false;
        last_ = now;
        admitted = admitted && pair_valid(meter_,reference_);
        meter_policy_.tick(now,admitted);
        reference_policy_.tick(now,admitted);
        if (!admitted || now < due_) return false;
        started_ = now;
        active_ = true;
        return true;
    }
    bool finish(PingSample meter, PingSample reference, bool cleanup,
                std::uint64_t now, bool admitted) {
        if (locked_) return false;
        if (now < last_) return lock_clock();
        if (!active_) return false;
        active_ = false;
        last_ = now;
        locked_ = !cleanup;
        if (!cleanup || !admitted || now-started_ >= 3000 ||
            meter == PingSample::local_error || reference == PingSample::local_error) {
            meter_policy_.tick(now,false);
            reference_policy_.tick(now,false);
        } else {
            observe(meter_policy_,meter,now);
            observe(reference_policy_,reference,now);
        }
        constexpr auto max = std::numeric_limits<std::uint64_t>::max();
        due_ = now > max-20000 ? max : now+20000;
        return !locked_;
    }
    PairedPingSnapshot snapshot(std::uint64_t now) const {
        if (locked_ || now < last_)
            return {meter_,reference_,PingState::unknown,PingState::unknown,now,true};
        return {meter_,reference_,meter_policy_.state(),reference_policy_.state(),now,locked_};
    }
    bool locked() const { return locked_; }
private:
    bool lock_clock() {
        active_=false; locked_=true;
        meter_policy_.tick(last_,false);
        reference_policy_.tick(last_,false);
        return false;
    }
    static void observe(PingPolicy& policy, PingSample sample, std::uint64_t now) {
        if ((policy.state()==PingState::unreachable && sample==PingSample::reply) ||
            (policy.state()==PingState::reachable && sample==PingSample::timeout))
            policy.tick(now,false);
        policy.observe(sample,now);
    }
    IPv4 meter_,reference_;
    PingPolicy meter_policy_{},reference_policy_{};
    std::uint64_t last_=0,started_=0,due_=0;
    bool active_=false,locked_=false;
};
}
