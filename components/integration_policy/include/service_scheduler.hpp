#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>

namespace powerwatch {
enum class Service : std::uint8_t { svitlobot, healthchecks, custom_url, ping, count };
enum class RequestAction { none, start, cancel };
enum class RequestResult { success, transient_failure, rate_limited, permanent_failure };
struct Request {
    RequestAction action = RequestAction::none;
    Service service = Service::count;
    std::uint64_t token = 0;
};

// Single-owner policy: the transport must acknowledge cancellation only
// after the request and its buffers are fully released.
class ServiceScheduler {
public:
    static constexpr std::uint64_t timeout_ms = 10000;
    static constexpr std::uint64_t min_interval_ms = 5000;
    static constexpr std::uint64_t max_interval_ms = 86400000;
    static constexpr std::uint64_t max_backoff_ms = 300000;

    bool configure(Service service, bool enabled, std::uint64_t interval,
                   std::uint64_t now) {
        if (!valid(service) || (enabled && (interval < min_interval_ms ||
                                            interval > max_interval_ms))) return false;
        auto& slot = slots_[index(service)];
        if (active_.service == service) return false;
        slot = {enabled, interval, now, 0};
        return true;
    }

    Request tick(std::uint64_t now, bool network_ready, bool time_valid,
                 std::uint32_t eligible = 0xffffffffU) {
        if (now < last_now_) return {};
        last_now_ = now;
        if (active_.service != Service::count) {
            if (!cancelled_ && (!network_ready || !time_valid ||
                               now >= deadline_)) {
                cancelled_ = true;
                return {RequestAction::cancel, active_.service, active_.token};
            }
            return {};
        }
        if (!network_ready || !time_valid) return {};
        for (std::size_t step = 0; step < size_; ++step) {
            const auto i = (cursor_ + step) % size_;
            if (!(eligible & (1U << i)) || !slots_[i].enabled ||
                now < slots_[i].due) continue;
            if (token_ == std::numeric_limits<std::uint64_t>::max()) return {};
            cursor_ = (i + 1) % size_;
            active_ = {RequestAction::start, static_cast<Service>(i), ++token_};
            deadline_ = add(now, timeout_ms);
            cancelled_ = false;
            return active_;
        }
        return {};
    }

    bool finish(std::uint64_t token, RequestResult result, std::uint64_t now,
                std::uint64_t retry_after_ms = 0) {
        if (active_.service == Service::count || token != active_.token ||
            now < last_now_) return false;
        last_now_ = now;
        auto& slot = slots_[index(active_.service)];
        if (result == RequestResult::success && !cancelled_ && now < deadline_) {
            slot.failures = 0;
            slot.due = add(now, slot.interval);
        } else if (result == RequestResult::permanent_failure && !cancelled_ &&
                   now < deadline_) {
            // Resume only after an explicit owner reconfiguration.
            slot.enabled = false;
        } else {
            if (slot.failures < 16) ++slot.failures;
            std::uint64_t delay = 1000ULL << (slot.failures - 1);
            if (delay > max_backoff_ms) delay = max_backoff_ms;
            if (result == RequestResult::rate_limited && retry_after_ms > delay)
                delay = retry_after_ms;
            slot.due = add(now, delay);
        }
        active_ = {};
        cancelled_ = false;
        return true;
    }

    bool busy() const { return active_.service != Service::count; }

private:
    struct Slot {
        bool enabled = false;
        std::uint64_t interval = 0, due = 0;
        unsigned failures = 0;
    };

    static constexpr std::size_t size_ = static_cast<std::size_t>(Service::count);
    static constexpr std::size_t index(Service service) {
        return static_cast<std::size_t>(service);
    }
    static constexpr bool valid(Service service) { return index(service) < size_; }
    static std::uint64_t add(std::uint64_t a, std::uint64_t b) {
        const auto max = std::numeric_limits<std::uint64_t>::max();
        return b > max - a ? max : a + b;
    }

    std::array<Slot, size_> slots_{};
    Request active_{};
    std::size_t cursor_ = 0;
    std::uint64_t deadline_ = 0, token_ = 0, last_now_ = 0;
    bool cancelled_ = false;
};
}
