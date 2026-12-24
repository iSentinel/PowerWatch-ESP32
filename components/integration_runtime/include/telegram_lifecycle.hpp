#pragma once
#include "delivery_chain.hpp"

namespace powerwatch {
enum class TelegramPhase { disabled, waiting, running, locked, stopped };

// What the screen and Healthchecks see. The bot is "running" only after
// Telegram has confirmed the token and the channel.
constexpr TelegramPhase confirmed_phase(TelegramPhase phase, bool verified) {
    return phase == TelegramPhase::running && !verified ? TelegramPhase::waiting : phase;
}

// Single task owner; stop and terminal failures never restart in this boot.
class TelegramLifecycle {
public:
    bool arm(bool admitted) {
        if (!admitted || phase_!=TelegramPhase::disabled) return false;
        phase_=TelegramPhase::waiting;
        return true;
    }
    template<class Driver>
    TelegramPhase step(Driver& driver,bool ready,bool stop) {
        if (phase_==TelegramPhase::disabled || terminal()) return phase_;
        if (stop) return phase_=TelegramPhase::stopped;
        if (!ready) return phase_;
        if (phase_==TelegramPhase::waiting) {
            phase_=driver.configure()?TelegramPhase::running:TelegramPhase::locked;
        } else if (driver.step()==ChainResult::locked) {
            phase_=TelegramPhase::locked;
        }
        return phase_;
    }
    TelegramPhase phase() const { return phase_; }
    bool terminal() const {
        return phase_==TelegramPhase::locked || phase_==TelegramPhase::stopped;
    }
private:
    TelegramPhase phase_=TelegramPhase::disabled;
};
}
