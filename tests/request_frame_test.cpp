#include "request_frame.hpp"
#include <cassert>
#include <cstdio>
#include <string>
using namespace powerwatch::management;
namespace {
constexpr std::string_view host="powerwatch.invalid";
constexpr std::string_view request="GET /api/v1/status HTTP/1.1\r\nHost: powerwatch.invalid\r\nAccept: */*\r\n\r\n";
void fragmentation() {
    for(std::size_t i=0;i<=request.size();++i) {
        RequestFrame frame;
        assert(frame.append(request.substr(0,i))==
               (i==request.size()?FrameState::complete:FrameState::incomplete));
        assert(frame.append(request.substr(i))==FrameState::complete);
        ReadRequest parsed{};
        assert(frame.consume(host,parsed) && parsed.target==RequestTarget::status);
        assert(!frame.consume(host,parsed) && parsed.target==RequestTarget::none);
    }
    RequestFrame bytewise;
    for(std::size_t i=0;i<request.size();++i)
        assert(bytewise.append(request.substr(i,1))==
            (i+1==request.size()?FrameState::complete:FrameState::incomplete));
    ReadRequest parsed{};
    assert(bytewise.consume(host,parsed));
}
void rejection() {
    ReadRequest parsed{};
    RequestFrame trailing;
    assert(trailing.append(std::string(request)+"x")==FrameState::rejected);
    assert(!trailing.consume(host,parsed));
    RequestFrame late;
    assert(late.append(request)==FrameState::complete);
    assert(late.append("x")==FrameState::rejected);
    assert(!late.consume(host,parsed));
    RequestFrame pipeline;
    assert(pipeline.append(std::string(request)+std::string(request))==FrameState::rejected);
    RequestFrame overflow;
    assert(overflow.append(std::string(read_request_max+1,'x'))==FrameState::rejected);
    RequestFrame full;
    assert(full.append(std::string(read_request_max,'x'))==FrameState::rejected);
    RequestFrame short_frame;
    assert(short_frame.append(request.substr(0,request.size()-1))==FrameState::incomplete);
    assert(!short_frame.consume(host,parsed));
    assert(short_frame.append(request)==FrameState::rejected);
    RequestFrame wrong_host;
    assert(wrong_host.append(request)==FrameState::complete);
    assert(!wrong_host.consume("other.invalid",parsed));
    RequestFrame ambiguous;
    assert(ambiguous.append("GET / HTTP/1.1\r\nHost: powerwatch.invalid\r\nContent-Length: 1\r\n\r\n")
           ==FrameState::complete);
    assert(!ambiguous.consume(host,parsed));
}
}
int main() {
    fragmentation(); rejection();
    std::printf("Request frame: PASS (%zu split positions, bytewise, trailing, overflow, malformed)\n",
                request.size()+1);
}
