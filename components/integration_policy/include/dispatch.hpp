#pragma once
#include "heartbeat_policy.hpp"
#include "https_policy.hpp"
#include "reply_token.hpp"
#include <array>
#include <cstdint>
#include <string_view>

namespace powerwatch {
struct DispatchSettings {
    bool healthchecks = false;
    bool svitlobot = false;
    bool custom = false;
    Supply supply = Supply::unverified;
    HealthSignal health = HealthSignal::unknown;
    std::string_view uuid{}, channel_key{}, custom_url{};
};

struct Dispatch {
    Request request{};
    Endpoint endpoint{};
};

struct TransportReport {
    bool transport_ok = false;
    bool cleanup_ok = false;
    bool rejected = false;
    bool exact_ok = false;
    int status = 0;
    std::uint64_t retry_ms = 0;
};

class DispatchController {
public:
    bool configure(Service service, bool enabled, std::uint64_t interval,
                   std::uint64_t now) {
        if (locked_ || service == Service::ping) return false;
        if (enabled && (service == Service::healthchecks ||
                        service == Service::svitlobot) &&
            interval < HeartbeatThrottle::minimum_ms) return false;
        return scheduler_.configure(service, enabled, interval, now);
    }

    Dispatch tick(const DispatchSettings& settings, std::uint64_t now,
                  bool network, bool time_valid) {
        if (locked_) return {};
        Endpoint endpoint{};
        std::uint32_t mask = 0;
        for (const auto service : supported_) {
            if (make_endpoint(endpoint, settings, service) &&
                (service == Service::custom_url || throttle_.ready(service, now)))
                mask |= bit(service);
        }
        const bool still_allowed = active_.service == Service::count ||
            (make_endpoint(endpoint, settings, active_.service) &&
             endpoint == active_endpoint_);
        const auto request = scheduler_.tick(now, network && still_allowed,
                                             time_valid, mask);
        if (request.action != RequestAction::start) return {request, {}};
        active_ = request;
        if (request.service != Service::custom_url)
            throttle_.admit(request.service, now);
        make_endpoint(endpoint, settings, request.service);
        active_endpoint_ = endpoint;
        return {request, endpoint};
    }

    bool finish(std::uint64_t token, const TransportReport& report,
                std::uint64_t now) {
        if (locked_ || active_.service == Service::count ||
            token != active_.token) return false;
        if (!report.cleanup_ok) {
            locked_ = true;  // Resource ownership uncertain: never dispatch again.
            return false;
        }
        const auto result = classify_report(active_.service, report);
        if (!scheduler_.finish(token, result, now, report.retry_ms)) return false;
        active_ = {};
        active_endpoint_.fill(0);
        return true;
    }

    bool locked() const { return locked_; }

private:
    static constexpr std::array<Service, 3> supported_{
        Service::svitlobot, Service::healthchecks, Service::custom_url};
    static constexpr std::uint32_t bit(Service s) {
        return 1U << static_cast<unsigned>(s);
    }
    static bool make_endpoint(Endpoint& endpoint, const DispatchSettings& s,
                              Service service) {
        switch (service) {
        case Service::svitlobot:
            return svitlobot_endpoint(endpoint, s.svitlobot, s.supply, s.channel_key);
        case Service::healthchecks:
            return healthchecks_endpoint(endpoint, s.healthchecks, s.uuid, s.health);
        case Service::custom_url:
            endpoint.fill(0);
            return s.custom && https_endpoint_valid(s.custom_url) &&
                   endpoint_join(endpoint, s.custom_url, {});
        default:
            return false;
        }
    }
    static RequestResult classify_report(Service service, const TransportReport& r) {
        if (r.rejected) return RequestResult::permanent_failure;
        if (!r.transport_ok) return RequestResult::transient_failure;
        switch (http_outcome(r.status)) {
        case HttpOutcome::rate_limit: return RequestResult::rate_limited;
        case HttpOutcome::retry: return RequestResult::transient_failure;
        case HttpOutcome::reject: return RequestResult::permanent_failure;
        case HttpOutcome::success:
            if (service == Service::healthchecks &&
                !healthchecks_accepted(true, true, r.status, r.exact_ok))
                return RequestResult::permanent_failure;
            // SvitloBot application response contract still needs qualification.
            if (service == Service::svitlobot)
                return RequestResult::permanent_failure;
            return RequestResult::success;
        }
        return RequestResult::permanent_failure;
    }
    ServiceScheduler scheduler_{};
    HeartbeatThrottle throttle_{};
    Request active_{};
    Endpoint active_endpoint_{};
    bool locked_ = false;
};
}
