#pragma once
#include "dispatch.hpp"
#include <atomic>

namespace powerwatch {
struct Completion {
    std::uint64_t token = 0;
    TransportReport report{};
};

// Exactly one supervisor and one worker. Release/acquire protects payloads.
// The supervisor cannot submit again until it consumes the completion.
class TransportMailbox {
public:
    bool submit(const Dispatch& request) {
        if (state_.load() != State::idle ||
            request.request.action != RequestAction::start ||
            request.request.token == 0 ||
            (request.request.service != Service::healthchecks &&
             request.request.service != Service::custom_url) ||
            request.endpoint.back() != 0) return false;
        job_ = request;
        token_ = request.request.token;
        cancelled_.store(false);
        state_.store(State::queued);
        return true;
    }
    bool take(Dispatch& request) {
        auto expected = State::queued;
        if (!state_.compare_exchange_strong(expected, State::running))
            return false;
        request = job_;
        job_ = {};
        return true;
    }
    bool cancel(std::uint64_t token) {
        const auto state = state_.load();
        if (token != token_ || (state != State::queued &&
                               state != State::running)) return false;
        cancelled_.store(true);
        return true;
    }
    const std::atomic_bool& cancellation() const { return cancelled_; }
    bool complete(std::uint64_t token, TransportReport report) {
        if (state_.load() != State::running || token != token_) return false;
        completion_ = {token, report};
        state_.store(State::completed);
        return true;
    }
    bool poll(Completion& result) {
        if (state_.load() != State::completed) return false;
        result = completion_;
        completion_ = {};
        token_ = 0;
        state_.store(result.report.cleanup_ok ? State::idle : State::locked);
        return true;
    }
    bool locked() const { return state_.load() == State::locked; }

private:
    enum class State { idle, queued, running, completed, locked };
    std::atomic<State> state_{State::idle};
    std::atomic_bool cancelled_{false};
    Dispatch job_{};
    Completion completion_{};
    std::uint64_t token_ = 0;
};
}
