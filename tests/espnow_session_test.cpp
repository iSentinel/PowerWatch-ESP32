#include "espnow_session.hpp"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace powerwatch::espnow;
namespace {
constexpr SessionScope scope{1,3,4};
constexpr SessionCheckpoint previous{scope,10};
SessionEvidence evidence(std::uint64_t epoch) {
    return {{{1,epoch,3,4},true,true,true,true},true};
}
void restart() {
    SessionAdmission owner(scope,previous,true);
    PeerBinding binding{};
    SessionCheckpoint next{};
    assert(!owner.binding(binding));
    assert(!owner.propose(evidence(10),next) && !next.epoch);
    assert(!owner.propose(evidence(9),next));
    assert(owner.propose(evidence(11),next) && next.epoch==11);
    assert(!owner.binding(binding));
    assert(owner.confirm(next,true));
    assert(owner.binding(binding) && binding.boot==11);
    assert(!owner.propose(evidence(12),next));
    // Reboot after the committed epoch: same sender epoch is no longer allowed.
    SessionAdmission reboot(scope,{scope,11},true);
    assert(!reboot.propose(evidence(11),next));
    assert(reboot.propose(evidence(12),next));
    assert(reboot.confirm(next,true));
    assert(reboot.binding(binding) && binding.boot==12);
    reboot.revoke();
    assert(!reboot.binding(binding) && !binding.boot);
}
void failure() {
    for(unsigned i=0;i<6;++i) {
        SessionAdmission owner(scope,previous,true);
        SessionCheckpoint next{};
        assert(owner.propose(evidence(11),next));
        bool durable=true;
        switch(i) {
        case 0:durable=false;break;
        case 1:++next.epoch;break;
        case 2:++next.scope.source;break;
        case 3:++next.scope.peer;break;
        case 4:++next.scope.revision;break;
        case 5:owner.revoke();break;
        }
        assert(!owner.confirm(next,durable));
        assert(owner.state()==SessionState::locked);
        assert(!owner.propose(evidence(12),next));
    }
    SessionAdmission unverified(scope,previous,false);
    SessionCheckpoint next{};
    assert(!unverified.propose(evidence(11),next));
    SessionAdmission wrong(scope,{{1,3,5},10},true);
    assert(!wrong.propose(evidence(11),next));
    SessionAdmission exhausted(scope,{scope,std::numeric_limits<std::uint64_t>::max()},true);
    assert(!exhausted.propose(evidence(1),next));
}
void gates() {
    for(unsigned i=0;i<8;++i) {
        SessionAdmission owner(scope,previous,true);
        auto e=evidence(11);
        switch(i) {
        case 0:e.gate.enabled=false;break;
        case 1:e.gate.peer_verified=false;break;
        case 2:e.gate.encrypted_unicast=false;break;
        case 3:e.gate.session_qualified=false;break;
        case 4:e.fresh_epoch_verified=false;break;
        case 5:++e.gate.binding.source;break;
        case 6:++e.gate.binding.peer;break;
        case 7:++e.gate.binding.revision;break;
        }
        SessionCheckpoint next{};
        assert(!owner.propose(e,next) && !next.epoch);
    }
    // Zero watermark is accepted only as a verified enrolled record,
    // never as an implicit fallback when persistent data is missing.
    SessionAdmission genesis(scope,{scope,0},true);
    SessionCheckpoint next{};
    assert(!genesis.propose(evidence(0),next));
    assert(genesis.propose(evidence(1),next));
    assert(genesis.confirm(next,true));
}
}
int main() {
    restart(); failure(); gates();
    std::printf("ESP-NOW session admission: PASS (epoch, durable receipt, restart, scope, faults; %zu bytes)\n",
                sizeof(SessionAdmission));
}
