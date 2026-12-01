#pragma once
#include "ha_connection.hpp"

namespace powerwatch::ha {
// Diagnostic-only workspace; caller supplies fresh storage once per probe.
struct HaQaWorkspace {
    ConnectionOwner owner;
    Message message;
    management::DeviceStatus sample;
};
static_assert(sizeof(HaQaWorkspace)<=2048,"HA QA workspace exceeds static budget");
bool offline_ha_smoke(HaQaWorkspace& workspace);
}
