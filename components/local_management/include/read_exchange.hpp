#pragma once
#include "read_session.hpp"
#include "read_response.hpp"
#include <algorithm>

namespace powerwatch::management {
// Synchronous adapter contract: current() and now_ms() come from the
// connection owner. write() returns actual bytes accepted, not a promise.
// No socket, TLS setup, request parser or credential verifier here.
template<class Driver>
bool read_exchange(ReadSession& session,Driver& driver,std::string_view method,
    std::string_view target,StatusSnapshot& snapshots,ReadResponse& workspace) {
    const auto now=driver.now_ms();
    const auto admission=session.claim(driver.current(),now);
    bool ok=admission.authenticated &&
        prepare_read_response(method,target,admission,snapshots,now,workspace);
    // Do not retain a previous response if admission failed before preparation.
    if(!ok) {
        session.close();
        workspace.header.fill(0); workspace.header_size=0;
        workspace.body.fill(0); workspace.body_size=0; workspace.status=503;
        return false;
    }
    const auto send=[&](std::string_view data) {
        while(!data.empty()) {
            const auto time=driver.now_ms();
            if(!session.send_allowed(driver.current(),time)) return false;
            if(workspace.status==200 && (time<now || time-now>250)) return false;
            const auto chunk=data.substr(0,512);
            if(driver.write(chunk)!=chunk.size()) return false;
            const auto after=driver.now_ms();
            if(!session.send_allowed(driver.current(),after)) return false;
            if(workspace.status==200 && (after<now || after-now>250)) return false;
            data.remove_prefix(chunk.size());
        }
        return true;
    };
    ok=send({workspace.header.data(),workspace.header_size}) &&
        send({workspace.body.data(),workspace.body_size});
    session.close();
    workspace.header.fill(0); workspace.header_size=0;
    workspace.body.fill(0); workspace.body_size=0; workspace.status=503;
    return ok;
}
}
