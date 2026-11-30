#pragma once

#include <array>
#include <cstdint>
#include <string_view>
#include "service_scheduler.hpp"

namespace powerwatch {
using Endpoint = std::array<char, 256>;
enum class Supply { unverified, direct_mains, backup };
enum class HealthSignal { healthy, unhealthy, unknown };

constexpr bool uuid_valid(std::string_view value) {
    if (value.size() != 36) return false;
    for (std::size_t i = 0; i < value.size(); ++i) {
        const char c = value[i];
        if (i == 8 || i == 13 || i == 18 || i == 23) {
            if (c != '-') return false;
        } else if (!((c >= '0' && c <= '9') ||
                     (c >= 'a' && c <= 'f') ||
                     (c >= 'A' && c <= 'F'))) return false;
    }
    return true;
}

inline bool endpoint_join(Endpoint& out, std::string_view prefix,
                          std::string_view key, std::string_view suffix = {}) {
    out.fill(0);
    if (prefix.size() + key.size() + suffix.size() >= out.size()) return false;
    std::size_t i = 0;
    for (const auto part : {prefix, key, suffix})
        for (const char c : part) out[i++] = c;
    return true;
}

inline bool healthchecks_endpoint(Endpoint& out, bool opt_in,
                                  std::string_view uuid, HealthSignal signal) {
    out.fill(0);
    if (!opt_in || !uuid_valid(uuid) || signal == HealthSignal::unknown)
        return false;
    return endpoint_join(out, "https://hc-ping.com/", uuid,
                         signal == HealthSignal::unhealthy ? "/fail" : "");
}

constexpr bool svitlo_key_valid(std::string_view key) {
    // Restrict initial implementation to URL-unreserved keys, not arbitrary input.
    if (key.empty() || key.size() > 96) return false;
    for (const char c : key) {
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '-' || c == '_')) return false;
    }
    return true;
}

inline bool svitlobot_endpoint(Endpoint& out, bool opt_in,
                               Supply supply, std::string_view key) {
    out.fill(0);
    if (!opt_in || supply != Supply::direct_mains || !svitlo_key_valid(key))
        return false;
    return endpoint_join(out,
        "https://api.svitlobot.in.ua/channelPing?channel_key=", key,
        "&model=PowerWatch-ESP32&app=0.1.0-dev");
}

// Independent per-service minimum spacing, including failed sends.
// A cold boot waits a full interval before the first request.
class HeartbeatThrottle {
public:
    bool ready(Service service, std::uint64_t now) const {
        if (service != Service::svitlobot && service != Service::healthchecks)
            return false;
        const auto last = service == Service::svitlobot ? svitlo_ : health_;
        return now >= last && now - last >= minimum_ms;
    }

    bool admit(Service service, std::uint64_t now) {
        if (!ready(service, now)) return false;
        auto& last = service == Service::svitlobot ? svitlo_ : health_;
        last = now;
        return true;
    }
    static constexpr std::uint64_t minimum_ms = 60000;
private:
    std::uint64_t svitlo_ = 0, health_ = 0;
};
}
