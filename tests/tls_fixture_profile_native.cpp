#include "mbedtls/ssl.h"
#include "fixture_tls_admission_owner.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <sys/socket.h>

extern "C" void app_main();
extern "C" bool pw_tls_fixture_qa_compile_anchor();
namespace {
unsigned markers=0,contexts=0;
}
void record_stack_log(bool unavailable,const char* tag,const char* format,...) {
    assert(!unavailable && std::strcmp(tag,"pw_tls_qa")==0);
    assert(std::strcmp(format,"TLS fixture QA DISARMED; no automatic invocation")==0);
    ++markers;
}
extern "C" void __real_mbedtls_ssl_init(mbedtls_ssl_context*);
extern "C" void __wrap_mbedtls_ssl_init(mbedtls_ssl_context* ssl) {
    ++contexts;
    __real_mbedtls_ssl_init(ssl);
}
extern "C" int __wrap_socket(int,int,int) {
    assert(false && "unexpected socket creation");
    return -1;
}
extern "C" int __wrap_connect(int,const sockaddr*,socklen_t) {
    assert(false && "unexpected socket connection");
    return -1;
}
void rejected_admission() {
    using namespace powerwatch;
    using namespace powerwatch::management;
    constexpr TimeAuthority authority{1,1};
    FixtureApproval plan{};
    plan.plan[0]=1; plan.root[0]=2; plan.leaf[0]=3; plan.commit[0]=4;
    plan.board[0]=5; plan.boot[0]=6;
    plan.port=8443; plan.not_before_ms=1000; plan.expires_ms=61000;
    FixtureOwnerCheck check{{plan.board,plan.boot,true,true,true,
        {authority,{1796083200,1000},true}},plan.commit};
    QualifiedTime clock(authority);
    assert(clock.observe({authority,1,check.admission.time.local,100,true},
                         check.admission.time));
    auto read=[](void* p){return *static_cast<FixtureOwnerCheck*>(p);};
    for (unsigned fault=0;fault<3;++fault) {
        FixtureBootAttempt boot;
        auto proposed=plan;
        if (fault==0) ++proposed.port;
        if (fault==1) ++check.running_commit[0];
        if (fault==2) check.admission.approval_verified=false;
        FixtureTlsAdmissionOwner owner(boot,plan,clock,read,&check);
        assert(owner.start(proposed,nullptr,0)==FixtureHandshakeState::denied);
        assert(!owner.resources() && contexts==2);
        check.running_commit=plan.commit;
        check.admission.approval_verified=true;
        FixtureTlsAdmissionOwner replay(boot,plan,clock,read,&check);
        assert(replay.start(plan,nullptr,0)==FixtureHandshakeState::denied);
        assert(!replay.resources() && contexts==2);
    }
}
void transient_admission_fault() {
    using namespace powerwatch;
    using namespace powerwatch::management;
    constexpr TimeAuthority authority{1,1};
    FixtureApproval plan{};
    plan.plan[0]=1; plan.root[0]=2; plan.leaf[0]=3; plan.commit[0]=4;
    plan.board[0]=5; plan.boot[0]=6;
    plan.port=8443; plan.not_before_ms=1000; plan.expires_ms=61000;
    struct Evidence {
        FixtureOwnerCheck value;
        unsigned reads=0,fault=0;
    };
    for (unsigned fault=0;fault<4;++fault) {
        Evidence input{{{plan.board,plan.boot,true,true,true,
            {authority,{1796083200,1000},true}},plan.commit},0,fault};
        QualifiedTime clock(authority);
        assert(clock.observe({authority,1,input.value.admission.time.local,100,true},
                             input.value.admission.time));
        auto read=[](void* p) {
            auto& f=*static_cast<Evidence*>(p);
            auto value=f.value;
            if (++f.reads==2) {
                if (f.fault==0) value.admission.approval_verified=false;
                if (f.fault==1) ++value.running_commit[0];
                if (f.fault==2) value.admission.isolated=false;
                if (f.fault==3) ++value.admission.boot[0];
            }
            return value;
        };
        FixtureBootAttempt boot;
        const auto before=contexts;
        auto probe=[](void*) { return ResourceProbe{}; };
        FixtureTlsAdmissionOwner owner(boot,plan,clock,read,&input,probe);
        assert(owner.start(plan,nullptr,0)==FixtureHandshakeState::denied);
        assert(contexts==before+1 && input.reads>2);
        // Denial occurred before TLS setup, not merely on malformed DER.
        assert(owner.resources());
        assert(!owner.resources()->observations()[0].attempted);
        assert(owner.step()==FixtureHandshakeState::denied);
        FixtureTlsAdmissionOwner replay(boot,plan,clock,read,&input);
        assert(replay.start(plan,nullptr,0)==FixtureHandshakeState::denied);
        assert(contexts==before+1);
    }
}
int main() {
    app_main();
    assert(markers==1 && contexts==0);
    assert(pw_tls_fixture_qa_compile_anchor());
    assert(contexts==1 && markers==1);
    assert(pw_tls_fixture_qa_compile_anchor());
    assert(contexts==2 && markers==1);
    rejected_admission();
    transient_admission_fault();
    std::puts("Native disarmed TLS QA startup: PASS (no automatic TLS init or socket)");
    std::puts("Native exclusive TLS admission: PASS (mismatch, commit, revocation, replay, transient evidence)");
}
