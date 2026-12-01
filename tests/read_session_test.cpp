#include "read_session.hpp"
#include <cassert>
#include <cstdio>
#include <limits>
using namespace powerwatch::management;
namespace {
constexpr PeerEvidence yes{1,2,3,true,true,true,true};
bool admitted(ReadAdmission a) {
    return a.enabled && a.local_peer && a.secure_transport && a.authenticated;
}
PeerEvidence bad(unsigned fault) {
    auto p=yes;
    switch(fault) {
    case 0:p.connection=0;break;
    case 1:p.principal=0;break;
    case 2:p.policy_revision=0;break;
    case 3:p.enabled=false;break;
    case 4:p.local_peer=false;break;
    case 5:p.tls_verified=false;break;
    case 6:p.reader_role=false;break;
    case 7:++p.connection;break;
    case 8:++p.principal;break;
    case 9:++p.policy_revision;break;
    }
    return p;
}
void admission() {
    for(unsigned fault=0;fault<10;++fault) {
        if(fault<7) {
            ReadSession denied;
            assert(!denied.begin(bad(fault),0));
            assert(!denied.begin(yes,1));
        }
        ReadSession claim;
        assert(claim.begin(yes,0));
        assert(!admitted(claim.claim(bad(fault),1)));
        assert(!admitted(claim.claim(yes,2)));
        ReadSession send;
        assert(send.begin(yes,0) && admitted(send.claim(yes,1)));
        assert(!send.send_allowed(bad(fault),2));
        assert(!send.send_allowed(yes,3));
    }
}
void lifetime() {
    ReadSession session;
    assert(session.begin(yes,100));
    assert(admitted(session.claim(yes,101)));
    assert(session.send_allowed(yes,5099));
    assert(!session.send_allowed(yes,5100));
    assert(!session.begin(yes,5200));
    ReadSession once;
    assert(once.begin(yes,0) && admitted(once.claim(yes,0)));
    assert(!admitted(once.claim(yes,1)) && !once.send_allowed(yes,1));
    ReadSession rollback;
    assert(rollback.begin(yes,10) && admitted(rollback.claim(yes,11)));
    assert(!rollback.send_allowed(yes,10));
    ReadSession early;
    assert(early.begin(yes,0) && !early.send_allowed(yes,0));
    assert(!admitted(early.claim(yes,0)));
    ReadSession expired;
    assert(expired.begin(yes,0) && !admitted(expired.claim(yes,5000)));
    ReadSession closed;
    assert(closed.begin(yes,0)); closed.close();
    assert(!admitted(closed.claim(yes,0)));
    ReadSession edge;
    const auto max=std::numeric_limits<std::uint64_t>::max();
    assert(edge.begin(yes,max-1) && admitted(edge.claim(yes,max)));
    assert(!edge.send_allowed(yes,0));
}
}
int main() {
    admission(); lifetime();
    std::puts("Read session: PASS (connection/principal/revision binding, one claim, expiry, revocation, rollback)");
}
