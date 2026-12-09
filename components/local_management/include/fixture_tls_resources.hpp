#pragma once
#include "resource_probe_types.hpp"
#include <array>
#include <cstddef>

namespace powerwatch::management {
enum class FixtureResourcePhase : std::size_t {
    before_setup,after_setup,before_handshake,after_tls_release,after_cleanup,count
};
struct FixtureResourceObservation {
    bool attempted=false;
    ResourceProbe sample{};
};
// Fixed bounded storage. No logging, allocations or inferred measurements.
class FixtureTlsResources {
public:
    using Probe=ResourceProbe (*)(void*);
    explicit FixtureTlsResources(Probe probe=nullptr,void* context=nullptr)
        :probe_(probe),context_(context) {}
    void capture(FixtureResourcePhase phase) {
        const auto index=static_cast<std::size_t>(phase);
        if (index>=observations_.size() || !probe_) return;
        auto& out=observations_[index];
        if (out.attempted) return;
        out.attempted=true;
        const auto r=probe_(context_);
        if (valid_resource_probe(r)) out.sample=r;
    }
    const auto& observations() const { return observations_; }
private:
    Probe probe_;
    void* context_;
    std::array<FixtureResourceObservation,
        static_cast<std::size_t>(FixtureResourcePhase::count)> observations_{};
};
}
