#include "monitor_raster.hpp"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <string_view>
#include <utility>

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
    // Check that each localized status letter is visible at its expected position.
    // Word spaces are deliberately skipped.
    for (auto item : {std::pair{MonitorStatus::present,U"Є СВІТЛО"},
                      std::pair{MonitorStatus::partial,U"ЧАСТКОВО"},
                      std::pair{MonitorStatus::absent,U"НЕМАЄ"},
                      std::pair{MonitorStatus::pending,U"ОЧІКУЄ"},
                      std::pair{MonitorStatus::unknown,U"НЕВІДОМО"},
                      std::pair{MonitorStatus::suspected_outage,U"ЙМОВІРНО"}}) {
        model.status=item.first;
        const std::u32string_view label(item.second);
        for (std::size_t k=0;k<label.size();++k) {
            if (label[k]==U' ') continue;
            bool visible=false;
            for (int y : {30,38}) {
                assert(render_monitor_band(model,y,8,data.data()+1,count));
                for (int r=0;r<8;++r)
                    for (int x=8+12*static_cast<int>(k);x<18+12*static_cast<int>(k);++x)
                        visible=visible || data[1+r*monitor_width+x]!=0x0841;
            }
            assert(visible);
        }
    }
    model.status=MonitorStatus::suspected_outage;
    assert(render_monitor_band(model,46,8,data.data()+1,count));
    for (int k=0;k<12;++k) {
        if(k==5) continue; // Word space.
        bool visible=false;
        for(int r=0;r<7;++r)
            for(int x=8+6*k;x<13+6*k;++x)
                visible=visible || data[1+r*monitor_width+x]!=0x0841;
        assert(visible);
    }
    // "З 14:05" and the TG mark are drawn; a band without them differs.
    const auto lit=[&](int band_y,int x0,int x1) {
        assert(render_monitor_band(model,band_y,8,data.data()+1,count));
        for(int r=0;r<7;++r)
            for(int x=x0;x<x1;++x)
                if(data[1+r*monitor_width+x]!=0x0841) return true;
        return false;
    };
    model.status=MonitorStatus::present;
    assert(!lit(46,8,80));
    model.since={'1','4',':','0','5',0};
    assert(lit(46,8,80));
    model.status=MonitorStatus::unknown;
    assert(!lit(46,8,80));  // no start time for an unknown state
    assert(!lit(219,112,124));
    model.telegram=TelegramBadge::locked;
    assert(lit(219,112,124));
    std::puts("Monitor raster: PASS (30 bands, guards, bounds, 6 localized statuses, since, TG mark)");
}
