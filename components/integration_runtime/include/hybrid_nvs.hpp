#pragma once
#include "hybrid_profile.hpp"

namespace powerwatch {
// Caller must initialize NVS and explicitly authorize reading the profile.
// Missing/invalid records stay disabled. Never creates or updates NVS.
bool load_hybrid_profile(bool admitted, HybridProfile& out);
}
