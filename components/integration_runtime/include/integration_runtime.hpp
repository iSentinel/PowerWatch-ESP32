#pragma once
#include "hybrid_supervisor.hpp"
namespace powerwatch {
// Exercises actual linked transport admission with no network access.
bool integration_offline_smoke();
// One exclusive supervisor caller. Requires explicit configuration,
// separately started workers and independently qualified time admission.
// No task creation or automatic activation by this function.
ShellyHealth step_power_check(HybridSupervisor& supervisor,bool trusted_time,
                              bool (*gate)()=nullptr);
}
