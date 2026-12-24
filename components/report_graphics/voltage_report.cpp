#include "voltage_report.hpp"
#include "report_font.hpp"
#include <algorithm>
#include <string_view>

namespace powerwatch::graphics {
namespace {
enum Color : std::uint8_t { bg,panel,grid,white,muted,phase1,phase2,phase3 };
constexpr Rgb palette[]={{12,19,31},{23,34,50},{51,65,85},{241,245,249},
                         {148,163,184},{52,211,153},{96,165,250},{251,191,36}};
static_assert(sizeof(palette)/sizeof(palette[0])==report_colors);
constexpr int left=116,right=688,span=right-left;
struct Row {
    int y;
    std::uint8_t* pixels;
    void rect(int x,int top,int w,int h,Color color) {
        if(y<top || y>=top+h) return;
        const int a=std::max(0,x),b=std::min(static_cast<int>(report_width),x+w);
        if(a<b) std::fill(pixels+a,pixels+b,color);
    }
    void text(int x,int top,std::u32string_view text,int scale,Color color) {
        if(y<top || y>=top+7*scale) return;
        for(auto c:text) {
            const auto bits=report_glyph(c)[(y-top)/scale];
            for(int k=0;k<5;++k)
                if(bits&(1U<<(4-k))) rect(x+k*scale,y,scale,1,color);
            x+=6*scale;
        }
    }
};
int x_of(std::size_t i,const VoltageReport& model) {
    if (model.elapsed_s)
        return left+static_cast<int>(model.elapsed_s[i]*span/
                                     model.elapsed_s[model.count-1]);
    return left+static_cast<int>(i*span/(model.count-1));
}
bool contiguous(const VoltageReport& model,std::size_t i) {
    return !model.elapsed_s ||
           model.elapsed_s[i]-model.elapsed_s[i-1]<=model.max_gap_s;
}
int y_of(unsigned value,int bottom,const VoltageReport& model) {
    const unsigned range=model.high-model.low;
    const unsigned above=std::clamp<unsigned>(value,model.low,model.high)-model.low;
    return bottom-static_cast<int>((above*64+range/2)/range);
}
// Short text made of parts, for example "160-280 В".
struct Label {
    std::array<char32_t,24> text{};
    std::size_t size=0;
    void add(std::u32string_view part) {
        for (auto c:part) if (size<text.size()) text[size++]=c;
    }
    void number(unsigned value,unsigned digits=1) {
        if (value>=10 || digits>1) number(value/10,digits>1?digits-1:1);
        const char32_t digit=U'0'+value%10;
        add({&digit,1});
    }
    std::u32string_view view() const { return {text.data(),size}; }
};
// The hours 0, 6, 12 and 18 inside the chart: a line in every panel and the
// time below. On a day with a clock change they may be an hour off.
void clock_marks(Row& row,const VoltageReport& model,bool lines) {
    constexpr int step=6*60;
    const int total=static_cast<int>(model.count-1)*model.point_minutes;
    for (int at=(model.start_minute+step-1)/step*step;at-model.start_minute<=total;at+=step) {
        const int x=left+(at-model.start_minute)*span/total;
        if (lines) { row.rect(x,row.y,1,1,grid); continue; }
        Label time;
        time.number(static_cast<unsigned>(at/60%24),2);
        time.add(U":00");
        row.text(std::min(x-29,static_cast<int>(right)-59),457,time.view(),2,muted);
    }
}
void segment(Row& row,int x0,int y0,int x1,int y1,Color color) {
    // Cover every intermediate vertical pixel, including steep changes.
    const int dx=x1-x0;
    if (!dx) {
        if (row.y>=std::min(y0,y1) && row.y<=std::max(y0,y1))
            row.rect(x0,row.y,1,1,color);
        return;
    }
    for(int x=x0;x<=x1;++x) {
        const int a=y0+(y1-y0)*(x-x0)/dx;
        const int b=y0+(y1-y0)*std::min(x-x0+1,dx)/dx;
        if(row.y>=std::min(a,b) && row.y<=std::max(a,b))
            row.rect(x,row.y,1,1,color);
    }
}
void value_text(Row& row,int top,std::uint16_t v,Color color) {
    if(v==missing_voltage) { row.text(558,top,U"-- В",2,muted); return; }
    std::array<char32_t,8> text{};
    unsigned n=0,whole=v/10;
    if(whole>=100) text[n++]=U'0'+whole/100;
    if(whole>=10) text[n++]=U'0'+(whole/10)%10;
    text[n++]=U'0'+whole%10; text[n++]=U'.'; text[n++]=U'0'+v%10;
    text[n++]=U' '; text[n++]=U'В';
    row.text(558,top,{text.data(),n},2,color);
}
void chart(Row& row,const VoltageReport& model,unsigned phase) {
    const int top=74+static_cast<int>(phase)*126;
    const int bottom=top+104;
    const auto color=static_cast<Color>(phase1+phase);
    row.rect(16,top,688,116,panel);
    const char32_t label[]{U'L',U'1'+phase};
    row.text(30,top+8,{label,2},3,color);
    value_text(row,top+10,model.samples[model.count-1][phase],color);
    for(int k=0;k<=2;++k) {
        const int y=bottom-k*32;
        row.rect(left,y,span+1,1,grid);
        Label volts;
        volts.number((model.low+(model.high-model.low)*static_cast<unsigned>(k)/2)/10);
        row.text(70,y-3,volts.view(),1,muted);
    }
    if(row.y<bottom-64 || row.y>bottom) return;
    if(model.start_minute>=0) clock_marks(row,model,true);
    for(std::size_t i=0;i<model.count;++i) {
        const auto v=model.samples[i][phase];
        if(v==missing_voltage) continue;
        const int x=x_of(i,model), y=y_of(v,bottom,model);
        if(row.y==y) row.rect(x,y,1,1,color);
        if(i && contiguous(model,i) && model.samples[i-1][phase]!=missing_voltage)
            segment(row,x_of(i-1,model),y_of(model.samples[i-1][phase],bottom,model),
                    x,y,color);
    }
}
void time_labels(Row& row,const VoltageReport& model) {
    if (model.start_minute>=0) return clock_marks(row,model,false);
    if (!model.elapsed_s) {
        row.text(116,457,U"ПОЧАТОК",2,muted);
        row.text(618,457,U"КІНЕЦЬ",2,muted);
        return;
    }
    row.text(116,457,U"00:00:00",2,muted);
    const auto total=model.elapsed_s[model.count-1];
    const unsigned h=total/3600,m=(total/60)%60,s=total%60;
    const char32_t label[]{U'0'+h/100,U'0'+(h/10)%10,U'0'+h%10,U':',
                           U'0'+m/10,U'0'+m%10,U':',U'0'+s/10,U'0'+s%10};
    const unsigned offset=h>=100?0:1;
    row.text(688-static_cast<int>((9-offset)*12),457,{label+offset,9-offset},2,muted);
}
}
bool valid_voltage_report(const VoltageReport& report) {
    if(!report.samples || report.count<2 || report.count>report_max_samples) return false;
    if (report.elapsed_s) {
        if (report.elapsed_s[0] || !report.max_gap_s ||
            report.max_gap_s>report_max_duration_s ||
            report.elapsed_s[report.count-1]>report_max_duration_s) return false;
        for (std::size_t i=1;i<report.count;++i)
            if (report.elapsed_s[i]<=report.elapsed_s[i-1]) return false;
    } else if (report.max_gap_s) return false;
    if (report.low>=report.high || report.high>4000) return false;
    if (report.start_minute>=0 && (report.elapsed_s || report.start_minute>=24*60 ||
                                   report.point_minutes<=0 || report.point_minutes>24*60)) return false;
    for(std::size_t i=0;i<report.count;++i)
        for(auto v:report.samples[i]) if(v!=missing_voltage && v>4000) return false;
    return true;
}
bool render_voltage_row(void* report,unsigned y,std::uint8_t* pixels,std::size_t width) {
    if(!report || !pixels || width!=report_width || y>=report_height) return false;
    const auto& model=*static_cast<const VoltageReport*>(report);
    if(!valid_voltage_report(model)) return false;
    Row row{static_cast<int>(y),pixels};
    row.rect(0,0,report_width,report_height,bg);
    row.text(20,13,U"НАПРУГА",4,white);
    row.text(20,49,U"ТРИ ФАЗИ",2,muted);
    Label scale;
    scale.add(U"ШКАЛА ");
    scale.number(model.low/10);
    scale.add(U"-");
    scale.number(model.high/10);
    scale.add(U" В");
    row.text(490,49,scale.view(),2,muted);
    for(unsigned p=0;p<3;++p) chart(row,model,p);
    time_labels(row,model);
    return true;
}
bool voltage_report_png(const VoltageReport& report,ByteSink sink,void* context) {
    if(!valid_voltage_report(report)) return false;
    auto view=report;
    return indexed_png(report_width,report_height,palette,report_colors,render_voltage_row,&view,sink,context);
}
}
