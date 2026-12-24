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
    default:return U"НЕВІДОМО";
    }
}
std::uint16_t status_color(MonitorStatus status) {
    switch(status) {
    case MonitorStatus::present:return green;
    case MonitorStatus::partial:
    case MonitorStatus::suspected_outage:
    case MonitorStatus::pending:return amber;
    case MonitorStatus::absent:return red;
    default:return muted;
    }
}
std::uint16_t telegram_color(TelegramBadge badge) {
    switch(badge) {
    case TelegramBadge::working:return green;
    case TelegramBadge::locked:return red;
    default:return amber;
    }
}

// Line under the status: "НЕМАЄ СВІТЛА З 14:05" for a ping-based outage,
// "З 14:05" for a known state; nothing when the start time is unknown.
void draw_since(Band& b,const MonitorModel& m) {
    std::array<char32_t,24> line{};
    std::size_t n=0;
    const auto add=[&](std::u32string_view text) {
        for (auto c:text) if (n<line.size()) line[n++]=c;
    };
    const bool suspected=m.status==MonitorStatus::suspected_outage;
    const bool known=suspected || m.status==MonitorStatus::present ||
                     m.status==MonitorStatus::partial || m.status==MonitorStatus::absent;
    if (suspected) add(U"НЕМАЄ СВІТЛА");
    if (known && m.since[0]) {
        add(suspected?U" З ":U"З ");
        for (std::size_t i=0;i<m.since.size() && m.since[i] && n<line.size();++i)
            line[n++]=static_cast<unsigned char>(m.since[i]);  // digits and ':' are ASCII
    }
    if (n) b.text(8,46,std::u32string_view(line.data(),n),1,suspected?amber:muted);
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
    draw_since(b,m);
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
    if (m.telegram!=TelegramBadge::off)
        b.text(112,219,std::u32string_view(U"TG"),1,telegram_color(m.telegram));
    return true;
}
}
