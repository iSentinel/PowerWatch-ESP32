#include "read_request.hpp"
#include <cassert>
#include <cstdio>
#include <string>
using namespace powerwatch::management;
namespace {
constexpr std::string_view host="powerwatch.local:443";
const std::string prefix="GET / HTTP/1.1\r\nHost: powerwatch.local:443\r\n";
void reject(std::string_view input,std::string_view authority=host) {
    ReadRequest r{RequestTarget::dashboard};
    assert(!parse_read_request(input,authority,r));
    assert(r.target==RequestTarget::none && request_path(r).empty());
}
void valid() {
    ReadRequest r{};
    assert(parse_read_request(prefix+"\r\n",host,r));
    assert(request_path(r)=="/");
    assert(parse_read_request("GET /api/v1/status HTTP/1.1\r\nhOsT: powerwatch.local:443  \r\n"
        "Connection: keep-alive\r\nContent-Length: 0\r\nAccept: */*\r\n\r\n",host,r));
    assert(request_path(r)=="/api/v1/status");
}
void invalid() {
    for(auto line:{"POST / HTTP/1.1","GET / HTTP/1.0","GET  / HTTP/1.1",
        "GET /?x=1 HTTP/1.1","GET /%61pi/v1/status HTTP/1.1",
        "GET /api/v1/status/ HTTP/1.1","GET https://powerwatch.local/ HTTP/1.1"})
        reject(std::string(line)+"\r\nHost: powerwatch.local:443\r\n\r\n");
    for(auto h:{"Host: powerwatch.local:443","HOST: evil.invalid",
        "Content-Length: 1","Content-Length: 00","Transfer-Encoding: chunked",
        "Expect: 100-continue","Connection: upgrade","Upgrade: websocket",
        "Trailer: x","TE: trailers","Cookie: fixture","Authorization: fixture",
        "Forwarded: for=fixture"," Host: powerwatch.local:443","Bad : value",
        "Bad\t: value","NoColon","Accept: x\r\naccept: y"})
        reject(prefix+h+"\r\n\r\n");
    reject("GET / HTTP/1.1\r\n\r\n");
    reject("GET / HTTP/1.1\r\nHost: evil.invalid\r\n\r\n");
    reject(prefix+"\r\nX");
    reject(prefix+"\r\n"+prefix+"\r\n");
    reject(prefix+"\n");
    reject(prefix+"X: value\n\r\n");
    auto nul=prefix+"X: value";
    nul.push_back('\0'); reject(nul+"\r\n\r\n");
    reject(prefix+"\r\n","wrong.local");
    reject(prefix+"\r\n","");
    reject(prefix+"\r\n","powerwatch.local\r\n");
}
void bounds() {
    ReadRequest r{};
    auto input=prefix;
    for(unsigned i=0;i<31;++i) input+="X-"+std::to_string(i)+": value\r\n";
    assert(parse_read_request(input+"\r\n",host,r));
    reject(input+"Extra: x\r\n\r\n");
    reject(prefix+"X: "+std::string(1022,'x')+"\r\n\r\n");
    auto large=prefix;
    for(unsigned i=0;i<4;++i)
        large+="X-"+std::to_string(i)+": "+std::string(1018,'x')+"\r\n";
    reject(large+"\r\n");
    const auto complete=prefix+"Accept: */*\r\n\r\n";
    for(std::size_t i=0;i<complete.size();++i) reject(std::string_view(complete).substr(0,i));
}
}
int main() {
    valid(); invalid(); bounds();
    std::puts("Read request parser: PASS (exact frame, Host, bounds, duplicate/framing rejection)");
}
