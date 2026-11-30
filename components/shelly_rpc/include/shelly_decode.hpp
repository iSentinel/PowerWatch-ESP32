#pragma once
#include "power_state.hpp"
#include <string_view>

namespace powerwatch {
enum class ShellyDecode { ok, malformed, component_error };

struct ShellyReading {
    Observation observation{};
    ShellyDecode result = ShellyDecode::malformed;
};

// Direct HTTP GET EM.GetStatus?id=0 response; no JSON-RPC envelope.
ShellyReading decode_em_status(std::string_view body, std::uint64_t now_ms);
}
