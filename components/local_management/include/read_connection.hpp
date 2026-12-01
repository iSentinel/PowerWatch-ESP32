#pragma once
#include "read_exchange.hpp"
#include "request_frame.hpp"

namespace powerwatch::management {
constexpr std::uint64_t request_budget_ms=1000;
// Qualified adapter, synchronous bounded read/write and close callbacks.
// No authentication, actual socket I/O or preemption is implemented here.
// Caller supplies one fresh session and exclusively owns both workspaces.
struct ConnectionResult {
    bool exchanged=false,closed=false;
};
template<class Driver>
ConnectionResult read_connection_result(ReadSession& session,Driver& driver,std::string_view authority,
    StatusSnapshot& snapshots,RequestFrame& frame,ReadResponse& response) {
    const auto start=driver.now_ms();
    const auto allowed=[&] {
        const auto now=driver.now_ms();
        return now>=start && now-start<=request_budget_ms &&
            session.receive_allowed(driver.current(),now);
    };
    bool ok=frame.state()==FrameState::incomplete && allowed();
    std::array<char,512> chunk{};
    while(ok && frame.state()==FrameState::incomplete) {
        if(!allowed()) { ok=false; break; }
        const auto n=driver.read(chunk.data(),chunk.size());
        if(!allowed() || !n || n>chunk.size()) { ok=false; break; }
        ok=frame.append({chunk.data(),n})!=FrameState::rejected;
    }
    ReadRequest request{};
    if(ok) ok=allowed() && frame.consume(authority,request);
    if(ok) ok=read_exchange(session,driver,"GET",request_path(request),snapshots,response);
    session.close();
    frame.discard();
    chunk.fill(0);
    response.header.fill(0); response.header_size=0;
    response.body.fill(0); response.body_size=0; response.status=503;
    const bool closed=driver.close();
    return {ok,closed};
}
template<class Driver>
bool read_connection(ReadSession& session,Driver& driver,std::string_view authority,
    StatusSnapshot& snapshots,RequestFrame& frame,ReadResponse& response) {
    const auto result=read_connection_result(session,driver,authority,snapshots,frame,response);
    return result.exchanged && result.closed;
}

}
