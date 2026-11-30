#include "monitor_raster.hpp"
#include <algorithm>
#include <cassert>
#include <cstdio>

using namespace powerwatch;
using namespace powerwatch::geek;
int main() {
    constexpr auto count=monitor_width*monitor_band_rows;
    std::array<std::uint16_t,count+2> data{};
    data.front()=data.back()=0xa55a;
    Observation o{{{{230,true},{0,true},{231,true}}},100,true};
    auto model=monitor_model(o,MainsState::partial,100,true,true);
    unsigned nonempty=0;
    for(int y=0;y<monitor_height;y+=monitor_band_rows) {
        assert(render_monitor_band(model,y,8,data.data()+1,count));
        assert(data.front()==0xa55a && data.back()==0xa55a);
        if(std::any_of(data.begin()+1,data.end()-1,[](auto c){return c!=0x0841;}))
            ++nonempty;
    }
    assert(nonempty>10);
    assert(!render_monitor_band(model,-1,8,data.data()+1,count));
    assert(!render_monitor_band(model,239,2,data.data()+1,count));
    assert(!render_monitor_band(model,0,9,data.data()+1,count));
    assert(!render_monitor_band(model,0,8,data.data()+1,count-1));
    assert(!render_monitor_band(model,0,8,nullptr,count));
    assert(render_monitor_band(model,239,1,data.data()+1,count));
    assert(data.front()==0xa55a && data.back()==0xa55a);
    std::array<std::uint16_t,count> partial{}, unknown{};
    assert(render_monitor_band(model,32,8,partial.data(),count));
    auto stale=monitor_model(o,MainsState::partial,20000,true,true);
    assert(render_monitor_band(stale,32,8,unknown.data(),count));
    assert(partial!=unknown);
    std::puts("Monitor raster: PASS (all 30 bands, guard words, bounds, state distinction)");
}
