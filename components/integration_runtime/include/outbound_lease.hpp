#pragma once
#include <atomic>

namespace powerwatch {
// Shared by the two outbound worker paths, not arbitrary SDK callers.
class OutboundArbiter {
public:
    enum class State { idle, busy, locked };
    class Lease {
    public:
        explicit Lease(OutboundArbiter& owner) : owner_(owner) {
            auto expected=State::idle;
            acquired_=owner_.state_.compare_exchange_strong(expected,State::busy);
        }
        Lease(const Lease&)=delete;
        Lease& operator=(const Lease&)=delete;
        ~Lease() {
            if (acquired_) owner_.state_.store(clean_?State::idle:State::locked);
        }
        explicit operator bool() const { return acquired_; }
        void cleanup_failed() { if (acquired_) clean_=false; }
    private:
        OutboundArbiter& owner_;
        bool acquired_=false,clean_=true;
    };
    bool locked() const { return state_.load()==State::locked; }
private:
    std::atomic<State> state_{State::idle};
};
inline OutboundArbiter outbound_https;
}
