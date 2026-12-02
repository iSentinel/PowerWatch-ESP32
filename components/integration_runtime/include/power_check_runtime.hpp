#pragma once
#include "hybrid_supervisor.hpp"
#include "https_transport.hpp"

namespace powerwatch {
enum class PowerCheckState { disabled, waiting, running, locked };
struct PowerCheckAdmission {
    bool local_running=false;
    bool network=false;
    bool trusted_time=false;
    bool transport_qualified=false;
};

// Sole boot-lifetime supervisor/transport owner. The caller supplies live
// qualification and continues stepping while gates are closed to drain work.
class PowerCheckRuntime {
public:
    PowerCheckRuntime() = default;
    PowerCheckRuntime(const PowerCheckRuntime&) = delete;
    PowerCheckRuntime& operator=(const PowerCheckRuntime&) = delete;

    bool configure(const HybridProfile& profile,bool opt_in,std::uint64_t now) {
        if (state_!=PowerCheckState::disabled || !opt_in ||
            !supervisor_.configure(profile,true,now)) return false;
        state_=PowerCheckState::waiting;
        last_=now;
        return true;
    }

    template<class Driver>
    void step(Driver& driver,BoundMeasurement meter,PairedPingSnapshot pair,
              std::uint64_t now,PowerCheckAdmission admission) {
        if (state_==PowerCheckState::disabled) return;
        if (now<last_) {
            state_=PowerCheckState::locked;
            now=last_;
        }
        last_=now;
        const bool allow=state_!=PowerCheckState::locked &&
            admission.local_running && admission.network &&
            admission.trusted_time && admission.transport_qualified;
        if (state_==PowerCheckState::waiting && allow) {
            if (!driver.start()) { state_=PowerCheckState::locked; return; }
            started_=true;
            state_=PowerCheckState::running;
        }
        if (!started_) return;
        supervisor_.step(driver,meter,pair,now,allow,allow);
        if (supervisor_.locked()) state_=PowerCheckState::locked;
    }
    PowerCheckState state() const { return state_; }
    bool busy() const { return supervisor_.busy(); }
private:
    HybridSupervisor supervisor_{};
    PowerCheckState state_=PowerCheckState::disabled;
    std::uint64_t last_=0;
    bool started_=false;
};

// Explicit caller only; no automatic production admission or time trust.
void step_external_power_check(PowerCheckRuntime& runtime,
                               PowerCheckAdmission admission,HttpsLiveGate gate=nullptr);
}
