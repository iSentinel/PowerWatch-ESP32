#pragma once
#include "fixture_tls_plan.hpp"

namespace powerwatch::management {
// Verify a domain-separated P-256 signature and the canonical plan.
// The key pin and plan digest must originate from independently trusted
// sources. No current-time, hardware identity or runtime authorization.
bool authenticate_fixture_tls_plan(std::string_view bytes,
    const std::array<unsigned char,32>& reviewed,
    const unsigned char* signature,std::size_t signature_size,
    const unsigned char* key,std::size_t key_size,
    const std::array<unsigned char,32>& trusted_key,FixtureApproval& output);
}
