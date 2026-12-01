#include "read_response.hpp"
#include <cassert>
#include <cstdio>
#include <string_view>
using namespace powerwatch::management;
namespace {
constexpr ReadAdmission yes{true,true,true,true};
void emit(const ReadResponse& r,const char* directory,const char* name) {
    char path[1024]{};
    const auto n=std::snprintf(path,sizeof(path),"%s/%s.http",directory,name);
    assert(n>0 && static_cast<std::size_t>(n)<sizeof(path));
    auto* f=std::fopen(path,"wb");
    assert(f && r.header_size && r.header_size<r.header.size());
    assert(std::fwrite(r.header.data(),1,r.header_size,f)==r.header_size);
    assert(std::fwrite(r.body.data(),1,r.body_size,f)==r.body_size);
    assert(std::fclose(f)==0);
}
}
int main(int argc,char** argv) {
    assert(argc==2);
    StatusSnapshot snapshots;
    DeviceStatus s{};
    s.uptime_ms=1000; s.network=true; s.supply=Supply::partial;
    s.voltage={2302,0,no_voltage};
    assert(snapshots.publish(s));
    ReadResponse response{};
    assert(prepare_read_response("GET","/",yes,snapshots,1000,response));
    emit(response,argv[1],"html");
    assert(prepare_read_response("GET","/api/v1/status",yes,snapshots,1001,response));
    emit(response,argv[1],"json");
    auto gate=yes; gate.authenticated=false;
    assert(prepare_read_response("GET","/",gate,snapshots,1002,response));
    emit(response,argv[1],"denied");
    for(char c:response.body) assert(!c);
    assert(prepare_read_response("POST","/",yes,snapshots,1002,response));
    emit(response,argv[1],"method");
    assert(prepare_read_response("GET","/other",yes,snapshots,1002,response));
    emit(response,argv[1],"missing");
    assert(prepare_read_response("GET","/api/v1/status",yes,snapshots,2001,response));
    emit(response,argv[1],"stale");
    gate=yes; gate.enabled=false;
    assert(prepare_read_response("GET","/",gate,snapshots,1002,response));
    emit(response,argv[1],"disabled");
    assert(snapshots.invalidate());
    assert(prepare_read_response("GET","/",yes,snapshots,1002,response));
    assert(response.status==503 && !response.body_size);
    std::puts("Offline read response: PASS (snapshot admission, framing, no stale body)");
}
