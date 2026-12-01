#include "resource_diagnostics.hpp"
#include <cassert>
#include <cstdio>
#include <limits>
using namespace powerwatch::management;
int main() {
    ResourceSnapshot r{50000,40000,30000,123456,1000,true};
    auto d=resource_diagnostics(r,2000);
    assert(d.available && d.age_ms==1000 && d.share_known &&
           d.largest_share_permille==600);
    assert(resource_diagnostics(r,61000).available);
    assert(!resource_diagnostics(r,61001).available);
    assert(!resource_diagnostics(r,999).available);
    r.internal_largest=50001;
    assert(!resource_diagnostics(r,2000).available);
    r.internal_largest=50000; r.internal_min=50001;
    assert(!resource_diagnostics(r,2000).available);
    r={0,0,0,0,1000,true};
    d=resource_diagnostics(r,1000);
    assert(d.available && !d.share_known && !d.largest_share_permille);
    constexpr auto max=std::numeric_limits<std::uint32_t>::max();
    r={max,max,max,max,1000,true};
    d=resource_diagnostics(r,1000);
    assert(d.available && d.share_known && d.largest_share_permille==1000);
    r.internal_largest=1;
    d=resource_diagnostics(r,1000);
    assert(d.share_known && !d.largest_share_permille);
    r.available=false;
    assert(!resource_diagnostics(r,1000).available);
    std::puts("Resource diagnostics: PASS (freshness, zero, bounds, widened ratio)");
}
