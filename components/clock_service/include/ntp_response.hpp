#pragma once
#include "ntp_cmac.hpp"
#include "clock_policy.hpp"

namespace powerwatch {
// A pure structural and timing check on a previously authenticated header.
// No authority, key, socket identity or replay state is established here.
using NtpOrigin=std::array<std::uint8_t,8>;
struct NtpResponseWindow {
    NtpOrigin origin{};
    std::uint64_t sent_ms=0,received_ms=0;
};
struct NtpEstimate {
    std::int64_t epoch_ms=0;
    std::uint64_t captured_ms=0;
    std::uint32_t uncertainty_ms=0;
};
constexpr std::uint64_t ntp_max_rtt_ms=200;
bool estimate_ntp_response(const NtpHeader& authenticated,
                           const NtpResponseWindow& window,NtpEstimate& out);
}
