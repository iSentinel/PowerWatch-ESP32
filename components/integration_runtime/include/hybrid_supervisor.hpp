#pragma once
#include "hybrid_profile.hpp"
#include "runtime_supervisor.hpp"

namespace powerwatch {
// Single owner of the existing HTTPS transport. Call periodically even
// when network/time gates are closed, to cancel and drain active work.
class HybridSupervisor {
public:
    HybridSupervisor() = default;
    HybridSupervisor(const HybridSupervisor&) = delete;
    HybridSupervisor& operator=(const HybridSupervisor&) = delete;

    bool configure(const HybridProfile& profile,bool admitted,std::uint64_t now) {
        if (configured_ || !admitted || !profile.enabled ||
            !hybrid_profile_valid(profile)) return false;
        if (!supervisor_.configure(Service::healthchecks,true,60000,now))
            return false;
        profile_=profile;
        configured_=true;
        last_=now;
        return true;
    }

    template<class Driver>
    ShellyHealth step(Driver& driver,BoundMeasurement meter,PairedPingSnapshot pair,
                      std::uint64_t now,bool network,bool trusted_time) {
        if (!configured_) return ShellyHealth::unknown;
        if (now<last_) {
            fault_=true;
            now=last_;
        }
        last_=now;
        const auto config=profile_.config();
        const auto health=fault_?ShellyHealth::unknown:
            hybrid_health(config,meter,pair,now,network);
        supervisor_.step(driver,power_check_settings(config,health),now,
                         network && !fault_,trusted_time && !fault_);
        return health;
    }

    bool busy() const { return supervisor_.busy(); }
    bool locked() const { return fault_ || supervisor_.locked(); }
private:
    HybridProfile profile_{};
    RuntimeSupervisor supervisor_{};
    std::uint64_t last_=0;
    bool configured_=false,fault_=false;
};
}
