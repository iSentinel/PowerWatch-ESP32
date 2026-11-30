#include "settings_policy.hpp"
#include <cassert>
#include <cstdio>

int main() {
    using namespace powerwatch;
    assert(settings_state(false, false, 0) == SettingsState::unavailable);
    assert(settings_state(false, true, 1) == SettingsState::unavailable);
    assert(settings_state(true, false, 0) == SettingsState::unconfigured);
    assert(settings_state(true, true, 1) == SettingsState::supported);
    assert(settings_state(true, true, 0) == SettingsState::unsupported);
    assert(settings_state(true, true, 2) == SettingsState::unsupported);
    std::puts("Settings policy: PASS (6 cases)");
}
