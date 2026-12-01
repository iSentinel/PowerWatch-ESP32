#include "espnow_session.hpp"

namespace powerwatch::espnow {
namespace {
bool same(SessionScope a,SessionScope b) {
    return a.source==b.source && a.peer==b.peer && a.revision==b.revision;
}
}
SessionAdmission::SessionAdmission(SessionScope expected,SessionCheckpoint loaded,
                                   bool store_verified):scope_(expected) {
    if(store_verified && scope_.source && scope_.peer && scope_.revision &&
       same(scope_,loaded.scope)) {
        epoch_=loaded.epoch;
        state_=SessionState::idle;
    }
}
bool SessionAdmission::propose(SessionEvidence evidence,SessionCheckpoint& next) {
    next={};
    if(state_!=SessionState::idle) return false;
    const auto& g=evidence.gate;
    const auto& b=g.binding;
    if(!g.enabled || !g.peer_verified || !g.encrypted_unicast ||
       !g.session_qualified || !evidence.fresh_epoch_verified ||
       !same(scope_,{b.source,b.peer,b.revision}) || b.boot<=epoch_) return false;
    pending_=b.boot;
    next={scope_,pending_};
    state_=SessionState::pending;
    return true;
}
bool SessionAdmission::confirm(SessionCheckpoint readback,bool durable_confirmed) {
    if(state_!=SessionState::pending) return false;
    if(!durable_confirmed || !same(scope_,readback.scope) ||
       readback.epoch!=pending_) {
        revoke(); return false;
    }
    epoch_=pending_;
    pending_=0;
    state_=SessionState::active;
    return true;
}
bool SessionAdmission::binding(PeerBinding& out) const {
    out={};
    if(state_!=SessionState::active) return false;
    out={scope_.source,epoch_,scope_.peer,scope_.revision};
    return true;
}
void SessionAdmission::revoke() {
    pending_=0;
    state_=SessionState::locked;
}
}
