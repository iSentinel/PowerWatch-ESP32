#include "read_route.hpp"
#include <cassert>
#include <cstdio>
#include <string>
using namespace powerwatch::management;
namespace {
constexpr ReadAdmission yes{true,true,true,true};
bool collect(void* context,std::string_view text) {
    static_cast<std::string*>(context)->append(text);
    return true;
}
bool deny(void*,std::string_view) { return false; }
void admission() {
    for(unsigned mask=0;mask<16;++mask) {
        const ReadAdmission gate{bool(mask&1),bool(mask&2),bool(mask&4),bool(mask&8)};
        for(auto target:{"/","/api/v1/status"}) {
            const auto plan=read_route("GET",target,gate);
            const unsigned expected=!(mask&1)?503:(!(mask&2)||!(mask&4))?403:
                !(mask&8)?401:200;
            assert(plan.status==expected);
            std::string result;
            assert(read_body("GET",target,gate,{},collect,&result)==(mask==15));
            assert(result.empty()==(mask!=15));
            if(mask!=15) assert(plan.page==ReadPage::none && plan.type.empty());
        }
    }
}
void exact_routes() {
    for(auto method:{"POST","HEAD","OPTIONS","PUT","PATCH","DELETE","get","GET "}) {
        assert(read_route(method,"/",yes).status==405);
        std::string result;
        assert(!read_body(method,"/",yes,{},collect,&result) && result.empty());
    }
    for(auto target:{"","//","/api/v1/status/","/api/v1/status?x=1","/%61pi/v1/status",
                    "/api/v1/../v1/status","/settings","/api/v1/config","http://host/"}) {
        assert(read_route("GET",target,yes).status==404);
        std::string result;
        assert(!read_body("GET",target,yes,{},collect,&result) && result.empty());
    }
    constexpr char nul[]{'/','\0','x'};
    assert(read_route("GET",{nul,sizeof(nul)},yes).status==404);
}
void bodies() {
    DeviceStatus s{};
    s.network=true; s.supply=Supply::present; s.voltage={2300,2310,2290};
    std::string result;
    const auto json=read_route("GET","/api/v1/status",yes);
    assert(json.page==ReadPage::status && json.type=="application/json");
    assert(read_body("GET","/api/v1/status",yes,s,collect,&result));
    char expected[status_json_capacity]{};
    assert(status_json(s,expected,sizeof(expected)) && result==expected);
    result.clear();
    const auto page=read_route("GET","/",yes);
    assert(page.page==ReadPage::dashboard && page.type=="text/html; charset=utf-8");
    assert(read_body("GET","/",yes,s,collect,&result));
    assert(result.find("230.0")!=std::string::npos);
    assert(!read_body("GET","/",yes,s,deny,nullptr));
    assert(!read_body("GET","/api/v1/status",yes,s,deny,nullptr));
    assert(!read_body("GET","/",yes,s,nullptr,nullptr));
}
}
int main() {
    admission(); exact_routes(); bodies();
    std::puts("Read route policy: PASS (all 16 gates, exact paths, no writes, body dispatch)");
}
