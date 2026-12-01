#include "read_route.hpp"

namespace powerwatch::management {
ReadPlan read_route(std::string_view method,std::string_view target,ReadAdmission g) {
    if(!g.enabled) return {503,ReadPage::none,{}};
    if(!g.local_peer || !g.secure_transport) return {403,ReadPage::none,{}};
    if(!g.authenticated) return {401,ReadPage::none,{}};
    if(method!="GET") return {405,ReadPage::none,{}};
    if(target=="/") return {200,ReadPage::dashboard,"text/html; charset=utf-8"};
    if(target=="/api/v1/status") return {200,ReadPage::status,"application/json"};
    return {404,ReadPage::none,{}};
}
bool read_body(std::string_view method,std::string_view target,ReadAdmission gate,
               const DeviceStatus& status,HtmlSink sink,void* context) {
    if(!sink) return false;
    const auto plan=read_route(method,target,gate);
    if(plan.status!=200) return false;
    if(plan.page==ReadPage::dashboard) return status_html(status,sink,context);
    if(plan.page==ReadPage::status) {
        char buffer[status_json_capacity]{};
        const auto n=status_json(status,buffer,sizeof(buffer));
        return n && sink(context,{buffer,n});
    }
    return false;
}
}
