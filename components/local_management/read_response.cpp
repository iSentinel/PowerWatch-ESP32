#include "read_response.hpp"
#include <cstdio>
#include <cstring>

namespace powerwatch::management {
namespace {
bool append(void* context,std::string_view text) {
    auto& r=*static_cast<ReadResponse*>(context);
    if(text.size()>r.body.size()-r.body_size) return false;
    if(!text.empty()) std::memcpy(r.body.data()+r.body_size,text.data(),text.size());
    r.body_size+=text.size();
    return true;
}
const char* reason(unsigned status) {
    switch(status) {
    case 200:return "OK";
    case 403:return "Forbidden";
    case 404:return "Not Found";
    case 405:return "Method Not Allowed";
    default:return "Service Unavailable";
    }
}
bool frame(ReadResponse& r,const char* type) {
    const int n=std::snprintf(r.header.data(),r.header.size(),
        "HTTP/1.1 %u %s\r\n"
        "Content-Type: %s\r\nContent-Length: %zu\r\n"
        "Connection: close\r\nCache-Control: no-store\r\n"
        "X-Content-Type-Options: nosniff\r\nX-Frame-Options: DENY\r\n"
        "Referrer-Policy: no-referrer\r\n"
        "Content-Security-Policy: default-src 'none'; style-src 'unsafe-inline'; "
        "frame-ancestors 'none'; base-uri 'none'; form-action 'none'\r\n"
        "%s\r\n",
        r.status,reason(r.status),type,r.body_size,
        r.status==405?"Allow: GET\r\n":"");
    if(n<=0 || static_cast<std::size_t>(n)>=r.header.size()) {
        r.header_size=0; r.body_size=0; return false;
    }
    r.header_size=static_cast<std::size_t>(n);
    return true;
}
}
bool prepare_read_response(std::string_view method,std::string_view target,
    ReadAdmission gate,StatusSnapshot& snapshots,std::uint64_t now,ReadResponse& out) {
    // Avoid a second 4 KiB automatic workspace.
    out.status=503; out.header.fill(0); out.header_size=0;
    out.body.fill(0); out.body_size=0;
    const auto plan=read_route(method,target,gate);
    // Authentication scheme is not selected. Do not emit a misleading
    // 401 challenge: deny unauthenticated requests with 403 for now.
    out.status=plan.status==401?403:plan.status;
    if(out.status!=200) return frame(out,"text/plain; charset=utf-8");
    DeviceStatus status{};
    if(!snapshots.read(now,status) ||
       !read_body(method,target,gate,status,append,&out)) {
        out.status=503; out.body.fill(0); out.body_size=0;
        return frame(out,"text/plain; charset=utf-8");
    }
    return frame(out,plan.type.data());
}
}
