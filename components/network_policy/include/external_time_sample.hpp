#pragma once
#include "qualified_time.hpp"

namespace powerwatch {
// Supplied by an independent authenticated source, NOT raw SNTP.
// UTC estimate is in milliseconds at the recorded local monotonic instant.
struct ExternalTimeSample {
    TimeAuthority authority{};
    std::uint64_t sequence=0;
    std::int64_t epoch_ms=0;
    std::uint64_t captured_ms=0;
    std::uint32_t uncertainty_ms=0;
    bool verified=false;
};

// Conservative projection from an authenticated estimate to a current
// local sample. No authentication, clock adjustment or network I/O.
constexpr std::uint64_t max_external_sample_age_ms=1000;
inline bool align_time_evidence(const ExternalTimeSample& sample,
                                const TimeCheck& now,TimeEvidence& out) {
    out={};
    constexpr auto earliest=ClockPolicy::earliest*1000;
    constexpr auto latest=ClockPolicy::latest*1000;
    if (!sample.verified || !sample.authority.source || !sample.authority.revision ||
        !sample.sequence || !now.authorized || !(sample.authority==now.authority) ||
        sample.epoch_ms<earliest || sample.epoch_ms>=latest ||
        now.local.epoch<ClockPolicy::earliest || now.local.epoch>=ClockPolicy::latest ||
        now.local.monotonic_ms<sample.captured_ms ||
        sample.uncertainty_ms>QualifiedTime::max_uncertainty_ms) return false;
    const auto age=now.local.monotonic_ms-sample.captured_ms;
    if (age>max_external_sample_age_ms) return false;
    const auto projected=sample.epoch_ms+static_cast<std::int64_t>(age);
    if (projected>=latest) return false;
    // Round to nearest second, adding quantization error and a provisional
    // elapsed-time allowance (1 ms capture resolution + 1 ms per second).
    const auto epoch=(projected+500)/1000;
    if (epoch>=ClockPolicy::latest) return false;
    const auto delta=epoch*1000-projected;
    const auto rounding=static_cast<std::uint64_t>(delta<0?-delta:delta);
    const auto uncertainty=std::uint64_t{sample.uncertainty_ms}+rounding+1+(age+999)/1000;
    if (uncertainty>QualifiedTime::max_uncertainty_ms) return false;
    const auto error=now.local.epoch-epoch;
    if (error<-QualifiedTime::max_error_s || error>QualifiedTime::max_error_s) return false;
    out={sample.authority,sample.sequence,{epoch,now.local.monotonic_ms},
         static_cast<std::uint32_t>(uncertainty),true};
    return true;
}
}
