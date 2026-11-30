#pragma once
#include "hybrid_profile.hpp"
#include "shelly_profile.hpp"

namespace powerwatch {
enum class LocalHybridState { disabled, waiting, running, locked };

// One boot-lifetime caller. A partial start is latched; no duplicate owners.
class LocalHybrid {
public:
    LocalHybrid() = default;
    LocalHybrid(const LocalHybrid&) = delete;
    LocalHybrid& operator=(const LocalHybrid&) = delete;

    bool configure(const HybridProfile& p,bool admitted) {
        if (state_!=LocalHybridState::disabled || !admitted ||
            !p.enabled || !hybrid_profile_valid(p)) return false;
        profile_=p;
        state_=LocalHybridState::waiting;
        return true;
    }

    template<class Driver>
    LocalHybridState step(Driver& driver) {
        if (state_!=LocalHybridState::waiting ||
            !driver.ready(profile_.meter,profile_.reference)) return state_;
        ShellyProfile credentials;
        if (!driver.load(profile_.meter,credentials) || !credentials.valid ||
            credentials.target!=profile_.meter ||
            !driver.start_pair(profile_.meter,profile_.reference) ||
            !driver.start_meter(profile_.meter,credentials.auth())) {
            state_=LocalHybridState::locked;
        } else {
            state_=LocalHybridState::running;
        }
        return state_;
    }

    LocalHybridState state() const { return state_; }
    HybridConfig config() const {
        return state_==LocalHybridState::running ? profile_.config() : HybridConfig{};
    }
private:
    HybridProfile profile_{};
    LocalHybridState state_=LocalHybridState::disabled;
};

LocalHybridState step_local_hybrid(LocalHybrid& runtime);
}
