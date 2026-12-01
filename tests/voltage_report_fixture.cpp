#include "voltage_report.hpp"
#include "report_font.hpp"
#include <cassert>
#include <cstdio>
#include <string_view>
using namespace powerwatch::graphics;
namespace {
bool sink(void* ctx,const std::uint8_t* bytes,std::size_t n) {
    return std::fwrite(bytes,1,n,static_cast<std::FILE*>(ctx))==n;
}
}
void timed_report(const char* path) {
    VoltageSample samples[]={{2300,2200,0},{2400,2200,4000},
                             {2500,2400,4000},{2600,2500,0},{2700,2600,0}};
    std::uint32_t times[]{0,1,20,900,1000};
    VoltageReport report{samples,5,times,100};
    assert(valid_voltage_report(report));
    auto* out=std::fopen(path,"wb");
    assert(out && voltage_report_png(report,sink,out));
    assert(std::ftell(out)==static_cast<long>(report_png_size));
    assert(std::fclose(out)==0);
    times[1]=0;
    assert(!valid_voltage_report(report));
    times[1]=21;
    assert(!valid_voltage_report(report));
    times[1]=1; times[4]=report_max_duration_s+1;
    assert(!valid_voltage_report(report));
    times[4]=report_max_duration_s;
    assert(valid_voltage_report(report));
    times[0]=1;
    assert(!valid_voltage_report(report));
    times[0]=0; report.max_gap_s=0;
    assert(!valid_voltage_report(report));
    report.elapsed_s=nullptr; report.max_gap_s=1;
    assert(!valid_voltage_report(report));
    std::puts("Elapsed-time report: PASS (irregular, same-column, gap, bounds)");
}
int main(int argc,char** argv) {
    assert(argc==3);
    timed_report(argv[2]);
    VoltageSample samples[]={{2300,2200,0},{2400,missing_voltage,0},
                             {missing_voltage,2400,4000},{2500,2500,4000},
                             {2500,missing_voltage,0}};
    VoltageReport report{samples,5};
    assert(valid_voltage_report(report));
    for(auto c:std::u32string_view(U"НАПРУГАТРИ ФАЗИШКАЛА 0-400 ВПОЧАТОККІНЕЦЬL123.--")) {
        if(c!=U' ') assert(report_glyph(c)!=report_glyph(U'?'));
    }
    std::array<std::uint8_t,report_width+2> row{};
    row.fill(255);
    assert(render_voltage_row(&report,178,row.data()+1,report_width));
    assert(row.front()==255 && row.back()==255);
    assert(!render_voltage_row(&report,480,row.data(),report_width));
    assert(!render_voltage_row(&report,0,row.data(),report_width-1));
    auto* out=std::fopen(argv[1],"wb");
    assert(out && voltage_report_png(report,sink,out));
    static_assert(report_png_size==181551);
    assert(std::ftell(out)==static_cast<long>(report_png_size));
    assert(std::fclose(out)==0);
    std::array<VoltageSample,report_max_samples> empty{};
    empty.fill({missing_voltage,missing_voltage,missing_voltage});
    VoltageReport absent{empty.data(),empty.size()};
    assert(valid_voltage_report(absent));
    for(unsigned y=0;y<report_height;++y) {
        assert(render_voltage_row(&absent,y,row.data()+1,report_width));
        for(unsigned x=116;x<=688;++x)
            if((y>=114 && y<=178)||(y>=240 && y<=304)||(y>=366 && y<=430))
                assert(row[x+1]<5);
    }
    assert(!valid_voltage_report({empty.data(),empty.size()+1}));
    samples[0][0]=4001;
    assert(!valid_voltage_report(report));
    assert(!render_voltage_row(&report,0,row.data(),report_width));
    assert(!valid_voltage_report({samples,1}));
    std::puts("Voltage report fixture: PASS");
}
