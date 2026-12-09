#include "monitor_raster.hpp"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <string_view>
#include <utility>

using namespace powerwatch;
using namespace powerwatch::geek;
static void compare_band_partitions(const MonitorModel& model) {
    constexpr auto width=monitor_width;
    constexpr auto height=monitor_height;
    constexpr auto max_rows=monitor_band_rows;
    std::array<std::uint16_t,width*height> reference{};
    for (int y=0;y<height;y+=max_rows)
        assert(render_monitor_band(model,y,std::min(max_rows,height-y),
                                   reference.data()+y*width,
                                   width*std::min(max_rows,height-y)));
    for (int step=1;step<=max_rows;++step) {
        std::array<std::uint16_t,width*max_rows+2> stripe{};
        for (int y=0;y<height;y+=step) {
            const auto rows=std::min(step,height-y);
            const auto used=static_cast<std::size_t>(rows*width);
            stripe.fill(0xa55a);
            assert(render_monitor_band(model,y,rows,stripe.data()+1,
                                       stripe.size()-2));
            assert(std::equal(stripe.begin()+1,stripe.begin()+1+used,
                              reference.begin()+y*width));
            assert(stripe.front()==0xa55a);
            assert(std::all_of(stripe.begin()+1+used,stripe.end(),
                               [](auto v){return v==0xa55a;}));
        }
    }
}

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
                      std::pair{MonitorStatus::suspected_outage,U"ЙМОВІРНО"},
                      std::pair{MonitorStatus::meter_unreachable,U"ЛІЧИЛЬНИК"}}) {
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
    model.status=MonitorStatus::meter_unreachable;
    assert(render_monitor_band(model,46,8,data.data()+1,count));
    const std::u32string_view unreachable=U"НЕДОСТУПНИЙ";
    for (std::size_t k=0;k<unreachable.size();++k) {
        bool visible=false;
        for(int r=0;r<7;++r)
            for(int x=8+6*static_cast<int>(k);x<13+6*static_cast<int>(k);++x)
                visible=visible || data[1+r*monitor_width+x]!=0x0841;
        assert(visible);
    }
    for (auto status : {MonitorStatus::present,MonitorStatus::partial,
                        MonitorStatus::absent,MonitorStatus::pending,
                        MonitorStatus::unknown,MonitorStatus::suspected_outage,
                        MonitorStatus::meter_unreachable}) {
        for (bool network : {false,true}) {
            auto view=network?model:stale;
            view.status=status;
            view.network=network;
            compare_band_partitions(view);
        }
    }
    std::puts("Monitor raster: PASS (bounds, 7 statuses, 14 frames, 8 band heights)");
}
