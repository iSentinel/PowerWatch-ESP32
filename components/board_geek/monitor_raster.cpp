#include "monitor_raster.hpp"
#include "monitor_band.hpp"
#include <algorithm>
#include <string_view>

namespace powerwatch::geek {
namespace {
using namespace detail;

std::u32string_view status_text(MonitorStatus status) {
    switch(status) {
    case MonitorStatus::present:return U"Є СВІТЛО";
    case MonitorStatus::partial:return U"ЧАСТКОВО";
    case MonitorStatus::absent:return U"НЕМАЄ";
    case MonitorStatus::pending:return U"ОЧІКУЄ";
    case MonitorStatus::suspected_outage:return U"ЙМОВІРНО";
    case MonitorStatus::meter_unreachable:return U"ЛІЧИЛЬНИК";
    default:return U"НЕВІДОМО";
    }
}
std::uint16_t status_color(MonitorStatus status) {
    switch(status) {
    case MonitorStatus::present:return green;
    case MonitorStatus::partial:
    case MonitorStatus::suspected_outage:
    case MonitorStatus::meter_unreachable:
    case MonitorStatus::pending:return amber;
    case MonitorStatus::absent:return red;
    default:return muted;
    }
}
}

bool render_monitor_band(const MonitorModel& m,int y,int rows,
                         std::uint16_t* pixels,std::size_t capacity) {
    if(!pixels || y<0 || y>=monitor_height || rows<=0 ||
       rows>monitor_band_rows || rows>monitor_height-y ||
       capacity<static_cast<std::size_t>(rows*monitor_width)) return false;
    Band b{y,rows,pixels};
    b.rect(0,0,monitor_width,monitor_height,bg);
    b.text(8,8,std::u32string_view(U"НАПРУГА"),2,white);
    b.text(8,30,status_text(m.status),2,status_color(m.status));
    if (m.status==MonitorStatus::suspected_outage)
        b.text(8,46,std::u32string_view(U"НЕМАЄ СВІТЛА"),1,amber);
    else if (m.status==MonitorStatus::meter_unreachable)
        b.text(8,46,std::u32string_view(U"НЕДОСТУПНИЙ"),1,amber);
    for(unsigned i=0;i<3;++i) {
        const int top=56+static_cast<int>(i)*48;
        const char label[]={'L',static_cast<char>('1'+i)};
        const auto& text=m.voltage[i];
        const auto end=std::find(text.begin(),text.end(),'\0');
        b.rect(5,top,125,43,panel);
        b.text(11,top+4,std::string_view(label,2),1,muted);
        std::array<char32_t,10> localized{};
        const auto length = static_cast<std::size_t>(end-text.begin());
        for (std::size_t k=0;k<length;++k)
            localized[k] = text[k]=='V' ? U'В' : static_cast<unsigned char>(text[k]);
        b.text(11,top+19,std::u32string_view(localized.data(),length),
               2,text[0]=='-'?muted:white);
    }
    b.text(8,219,std::u32string_view(m.network?U"WIFI Є":U"WIFI НЕМАЄ"),1,m.network?green:muted);
    return true;
}
}
