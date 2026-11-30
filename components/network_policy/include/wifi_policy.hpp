#pragma once

#include <cstdint>

namespace powerwatch {

enum class WifiState { disabled, waiting, connecting, online };
enum class WifiAction { none, connect, disconnect };

// Pure policy; time is monotonic milliseconds. No radio or credentials.
class WifiPolicy {
public:
    static constexpr std::uint64_t timeout_ms = 15000;
    static constexpr std::uint64_t min_backoff_ms = 1000;
    static constexpr std::uint64_t max_backoff_ms = 60000;

    WifiAction configure(bool enabled, std::uint64_t now) {
        if (!enabled) {
            const bool active = state_ == WifiState::connecting ||
                                state_ == WifiState::online;
            state_ = WifiState::disabled;
            reset_backoff(now);
            return active ? WifiAction::disconnect : WifiAction::none;
        }
        if (state_ == WifiState::disabled) {
            state_ = WifiState::waiting;
            reset_backoff(now);
        }
        return WifiAction::none;
    }

    WifiAction tick(std::uint64_t now) {
        if (state_ == WifiState::connecting && elapsed(now, timeout_ms)) {
            failed(now);
            return WifiAction::disconnect;
        }
        if (state_ == WifiState::waiting && elapsed(now, wait_)) {
            state_ = WifiState::connecting;
            since_ = now;
            ++attempt_;
            return WifiAction::connect;
        }
        return WifiAction::none;
    }

    void got_ip(std::uint64_t attempt, std::uint64_t now) {
        if (state_ != WifiState::connecting || attempt != attempt_) return;
        state_ = WifiState::online;
        reset_backoff(now);
    }

    void disconnected(std::uint64_t attempt, std::uint64_t now) {
        if (attempt != attempt_) return;
        if (state_ == WifiState::connecting || state_ == WifiState::online) {
            failed(now);
        }
    }

    WifiState state() const { return state_; }
    std::uint64_t attempt() const { return attempt_; }
    std::uint64_t wait_ms() const { return wait_; }

private:
    bool elapsed(std::uint64_t now, std::uint64_t duration) const {
        return now >= since_ && now - since_ >= duration;
    }

    void reset_backoff(std::uint64_t now) {
        since_ = now;
        wait_ = 0;
        next_wait_ = min_backoff_ms;
    }

    void failed(std::uint64_t now) {
        state_ = WifiState::waiting;
        since_ = now;
        wait_ = next_wait_;
        next_wait_ = next_wait_ >= max_backoff_ms / 2
                         ? max_backoff_ms : next_wait_ * 2;
    }

    WifiState state_ = WifiState::disabled;
    std::uint64_t since_ = 0, wait_ = 0, next_wait_ = min_backoff_ms;
    std::uint64_t attempt_ = 0;
};

}
