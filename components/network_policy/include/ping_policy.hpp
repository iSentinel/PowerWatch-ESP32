#pragma once
#include <cstdint>

namespace powerwatch {
enum class PingState { unknown, reachable, unreachable };
enum class PingSample { reply, timeout, local_error };
enum class PingChange { none, reachable, unreachable, unknown };

// Reachability is independent of mains and wall-clock validity.
class PingPolicy {
public:
    static constexpr unsigned confirmations = 3;
    static constexpr std::uint64_t freshness_ms = 90000;

    PingChange observe(PingSample sample, std::uint64_t now) {
        if (seen_ && now <= last_) return PingChange::none;
        const auto gap_change = seen_ && now - last_ > freshness_ms
                                ? invalidate() : PingChange::none;
        seen_ = true;
        last_ = now;
        if (sample == PingSample::local_error) {
            const auto change = invalidate();
            return gap_change != PingChange::none ? gap_change : change;
        }
        if (sample == PingSample::reply) {
            failures_ = 0;
            if (replies_ < confirmations) ++replies_;
            if (replies_ == confirmations) return transition(PingState::reachable);
        } else {
            replies_ = 0;
            if (failures_ < confirmations) ++failures_;
            if (failures_ == confirmations) return transition(PingState::unreachable);
        }
        return gap_change;
    }

    PingChange tick(std::uint64_t now, bool network_ready) {
        if (!network_ready || !seen_ || now < last_ ||
            now - last_ > freshness_ms) return invalidate();
        return PingChange::none;
    }

    PingState state() const { return state_; }

private:
    PingChange invalidate() {
        replies_ = failures_ = 0;
        return transition(PingState::unknown);
    }
    PingChange transition(PingState state) {
        if (state_ == state) return PingChange::none;
        state_ = state;
        switch (state) {
        case PingState::reachable: return PingChange::reachable;
        case PingState::unreachable: return PingChange::unreachable;
        default: return PingChange::unknown;
        }
    }
    PingState state_ = PingState::unknown;
    unsigned replies_ = 0, failures_ = 0;
    std::uint64_t last_ = 0;
    bool seen_ = false;
};
}
