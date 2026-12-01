#include "status_html.hpp"
#include <cassert>
#include <cstdio>
using namespace powerwatch::management;
using namespace powerwatch::schedule;
namespace {
bool file_sink(void* context,std::string_view text) {
    return std::fwrite(text.data(),1,text.size(),static_cast<std::FILE*>(context))==text.size();
}
struct Count { std::size_t calls=0,bytes=0,limit=0; };
bool bounded(void* ctx,std::string_view text) {
    auto& c=*static_cast<Count*>(ctx);
    ++c.calls;
    if(text.size()>c.limit-c.bytes) return false;
    c.bytes+=text.size(); return true;
}
void emit(const DeviceStatus& s,const char* path) {
    auto* f=std::fopen(path,"wb");
    assert(f && status_html(s,file_sink,f));
    const auto size=std::ftell(f);
    assert(size>0 && size<4096 && std::fclose(f)==0);
    Count c{0,0,static_cast<std::size_t>(size)};
    assert(status_html(s,bounded,&c) && c.bytes==c.limit);
    c={0,0,static_cast<std::size_t>(size-1)};
    assert(!status_html(s,bounded,&c));
    assert(!status_html(s,nullptr,nullptr));
}
}
int main(int argc,char** argv) {
    assert(argc==5);
    DeviceStatus s{};
    s.network=true; s.supply=Supply::partial; s.voltage={2302,0,no_voltage};
    s.telegram=Service::running; s.healthchecks=Service::waiting;
    s.resources={10000,8000,9000,123456,0,true};
    s.forecast_mode=Mode::scheduled; s.forecast_slot=Slot::scheduled_off;
    emit(s,argv[1]);
    s.network=false; s.resources.available=false;
    s.forecast_mode=Mode::emergency;
    emit(s,argv[2]);
    s.uptime_ms=100000;
    s.resources={10000,8000,9000,123456,39999,true};
    emit(s,argv[3]);
    s.resources={0,0,0,0,s.uptime_ms,true};
    emit(s,argv[4]);
    std::puts("Offline HTML dashboard: PASS (stream bounds and failed sink)");
}
