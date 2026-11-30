#pragma once

#include <cstdint>

namespace powerwatch {
enum class SettingsState { unavailable, unconfigured, supported, unsupported };
inline constexpr std::uint32_t settings_schema = 1;

// No migrations or fallback erasure; unknown schemas fail closed.
constexpr SettingsState settings_state(bool readable, bool found,
                                       std::uint32_t version) {
    if (!readable) return SettingsState::unavailable;
    if (!found) return SettingsState::unconfigured;
    return version == settings_schema ? SettingsState::supported
                                      : SettingsState::unsupported;
}
}
