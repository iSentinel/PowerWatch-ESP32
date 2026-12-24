#pragma once
#include <cstdint>
#include <limits>

namespace powerwatch {
// unchanged: Telegram refused an edit only because the text is the same.
enum class RetryResult { accepted, rate_limited, rejected, uncertain, unchanged };

// Boot-local gate. A verified Bot API rejection is required for rate_limited.
// Caller must durably settle the delivery transaction before unlocking it.
class DeliveryRetry {
public:
    static constexpr std::uint64_t minimum_ms = 60000;

    bool begin(std::uint64_t now) {
        if (!advance(now) || locked_ || active_ || now < due_) return false;
        active_ = true;
        return true;
    }

    bool finish(RetryResult result, std::uint64_t now,
                std::uint64_t retry_after_seconds = 0) {
        if (!advance(now) || !active_ || locked_) return false;
        active_ = false;
        if (result == RetryResult::accepted) {
            failures_ = 0;
            delay(now, minimum_ms);
        } else if (result == RetryResult::rate_limited) {
            const auto max = std::numeric_limits<std::uint64_t>::max();
            const auto ms = retry_after_seconds > max/1000
                          ? max : retry_after_seconds*1000;
            delay(now, ms > minimum_ms ? ms : minimum_ms);
            if (++failures_ >= 3) locked_ = true;
        } else {
            locked_ = true;
        }
        return true;
    }

    bool locked() const { return locked_; }
    std::uint64_t due() const { return due_; }

private:
    bool advance(std::uint64_t now) {
        if (now < last_) { locked_ = true; return false; }
        last_ = now;
        return true;
    }
    void delay(std::uint64_t now, std::uint64_t ms) {
        const auto max = std::numeric_limits<std::uint64_t>::max();
        due_ = ms >= max-now ? max : now+ms;
        if (due_ == max) locked_ = true;
    }
    std::uint64_t last_ = 0, due_ = 0;
    unsigned failures_ = 0;
    bool active_ = false, locked_ = false;
};
}
