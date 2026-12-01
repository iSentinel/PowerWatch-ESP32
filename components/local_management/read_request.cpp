#include "read_request.hpp"
#include <array>

namespace powerwatch::management {
namespace {
bool token(char c) {
    return (c>='a' && c<='z') || (c>='A' && c<='Z') ||
        (c>='0' && c<='9') || std::string_view("!#$%&'*+-.^_`|~").find(c)!=std::string_view::npos;
}
char lower(char c) { return c>='A' && c<='Z'?static_cast<char>(c+32):c; }
bool equal_ci(std::string_view a,std::string_view b) {
    if(a.size()!=b.size()) return false;
    for(std::size_t i=0;i<a.size();++i) if(lower(a[i])!=lower(b[i])) return false;
    return true;
}
bool take_line(std::string_view& input,std::string_view& line) {
    const auto end=input.find("\r\n");
    if(end==std::string_view::npos || end>1024) return false;
    line=input.substr(0,end); input.remove_prefix(end+2);
    for(unsigned char c:line) if(c<32 || c>126) return false;
    return true;
}
std::string_view trim(std::string_view value) {
    while(!value.empty() && value.front()==' ') value.remove_prefix(1);
    while(!value.empty() && value.back()==' ') value.remove_suffix(1);
    return value;
}
bool authority_valid(std::string_view value) {
    if(value.empty() || value.size()>128) return false;
    for(char c:value) {
        if(!((c>='a' && c<='z') || (c>='A' && c<='Z') ||
             (c>='0' && c<='9') || c=='.' || c=='-' || c==':')) return false;
    }
    return true;
}
bool allowed_header(std::string_view name,std::string_view value,
                    std::string_view authority,bool& host) {
    if(equal_ci(name,"host")) {
        host=value==authority; return host;
    }
    if(equal_ci(name,"content-length")) return value=="0";
    if(equal_ci(name,"connection"))
        return equal_ci(value,"close") || equal_ci(value,"keep-alive");
    for(auto forbidden:{"transfer-encoding","expect","upgrade","trailer","te",
            "proxy-connection","forwarded","x-forwarded-host","x-forwarded-for",
            "x-forwarded-proto","authorization","proxy-authorization","cookie"})
        if(equal_ci(name,forbidden)) return false;
    return true;
}
bool headers(std::string_view input,std::string_view authority) {
    std::array<std::string_view,32> names{};
    std::size_t count=0;
    bool host=false;
    while(!input.empty()) {
        std::string_view line;
        if(!take_line(input,line)) return false;
        if(line.empty()) return host && input.empty();
        const auto colon=line.find(':');
        if(!colon || colon==std::string_view::npos || colon>64 || count==names.size())
            return false;
        const auto name=line.substr(0,colon);
        for(char c:name) if(!token(c)) return false;
        for(std::size_t i=0;i<count;++i) if(equal_ci(name,names[i])) return false;
        names[count++]=name;
        if(!allowed_header(name,trim(line.substr(colon+1)),authority,host)) return false;
    }
    return false;
}
}
bool parse_read_request(std::string_view frame,std::string_view authority,ReadRequest& out) {
    out={};
    if(frame.empty() || frame.size()>read_request_max || !authority_valid(authority))
        return false;
    std::string_view line;
    if(!take_line(frame,line)) return false;
    auto target=RequestTarget::none;
    if(line=="GET / HTTP/1.1") target=RequestTarget::dashboard;
    if(line=="GET /api/v1/status HTTP/1.1") target=RequestTarget::status;
    if(target==RequestTarget::none || !headers(frame,authority)) return false;
    out.target=target;
    return true;
}
std::string_view request_path(ReadRequest request) {
    switch(request.target) {
    case RequestTarget::dashboard:return "/";
    case RequestTarget::status:return "/api/v1/status";
    default:return {};
    }
}
}
