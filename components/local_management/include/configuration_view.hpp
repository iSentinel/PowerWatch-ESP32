#pragma once
#include <array>
#include <cstddef>
#include <cstdint>

namespace powerwatch::management {
enum class ConfigIntent { unknown, disabled, enabled };
enum class ProfileState { unknown, missing, invalid, disabled, configured };
enum class ConfigService { wifi, shelly, telegram, healthchecks, schedule, count };
constexpr auto config_service_count=static_cast<std::size_t>(ConfigService::count);
constexpr std::uint64_t config_max_age_ms=60000;
struct ConfigObservation {
    ConfigIntent intent=ConfigIntent::unknown;
    ProfileState profile=ProfileState::unknown;
    std::uint64_t observed_ms=0;
    bool available=false;
};
using ConfigObservations=std::array<ConfigObservation,config_service_count>;
struct ConfigEntry {
    ConfigIntent intent=ConfigIntent::unknown;
    ProfileState profile=ProfileState::unknown;
};
struct ConfigurationView {
    std::array<ConfigEntry,config_service_count> entries{};
};
// Projection of owner's independently validated, non-secret observations.
// A configured profile is not proof of runtime readiness or authorization.
ConfigurationView configuration_view(const ConfigObservations& observations,
                                     std::uint64_t now);
constexpr std::size_t configuration_json_capacity=768;
std::size_t configuration_json(const ConfigurationView& view,char* output,
                               std::size_t capacity);
}
