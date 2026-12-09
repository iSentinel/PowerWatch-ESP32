#pragma once
#include "fixture_tls_admission.hpp"
#include <string_view>

namespace powerwatch::management {
// Exact canonical bytes and independently supplied digest only.
// Parsing does not authenticate approval or authorize any operation.
// On failure output is cleared. Input and digest must not alias output.
bool parse_fixture_tls_plan(std::string_view bytes,
    const std::array<unsigned char,32>& reviewed,FixtureApproval& output);
}
