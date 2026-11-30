#pragma once
#include "ping_policy.hpp"
#include <cstdint>
#include <limits>

namespace powerwatch {
struct PingCommand {
    enum class Action { none, start, cancel };
    Action action = Action::none;
    std::uint64_t token = 0;
};

// Single-owner cadence, one active probe until close is acknowledged.
class PingRuntime {
public:
    static constexpr std::uint64_t interval_ms = 20000;
    static constexpr std::uint64_t deadline_ms = 2000;

    PingCommand tick(std::uint64_t now, bool admitted) {
        if (now < last_now_ || locked_) return {};
        last_now_ = now;
        policy_.tick(now, admitted);
        if (active_) {
            if (!cancelled_ && (!admitted || now - started_ >= deadline_ms)) {
                cancelled_ = true;
                policy_.tick(now, false);
                return {PingCommand::Action::cancel, token_};
            }
            return {};
        }
        if (!admitted || now < due_ ||
            token_ == std::numeric_limits<std::uint64_t>::max()) return {};
        active_ = true;
        cancelled_ = false;
        started_ = now;
        return {PingCommand::Action::start, ++token_};
    }

    bool finish(std::uint64_t token, PingSample sample, bool cleanup_ok,
                std::uint64_t now, bool admitted) {
        if (!active_ || token != token_ || now < last_now_ || locked_)
            return false;
        last_now_ = now;
        active_ = false;
        if (!cleanup_ok) {
            locked_ = true;
            policy_.tick(now, false);
            return false;
        }
        if (cancelled_ || !admitted || now - started_ >= deadline_ms)
            sample = PingSample::local_error;
        policy_.observe(sample, now);
        due_ = now > std::numeric_limits<std::uint64_t>::max() - interval_ms
             ? std::numeric_limits<std::uint64_t>::max() : now + interval_ms;
        return true;
    }

    PingState state() const { return policy_.state(); }
    bool locked() const { return locked_; }
    bool busy() const { return active_; }

private:
    PingPolicy policy_{};
    std::uint64_t token_ = 0, last_now_ = 0, started_ = 0, due_ = 0;
    bool active_ = false, cancelled_ = false, locked_ = false;
};
}
