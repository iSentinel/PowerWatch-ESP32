#pragma once
#include "fixture_tls_admission.hpp"
#include "fixture_tls_loopback.hpp"
#include <optional>

namespace powerwatch::management {
// One instance per boot, shared by all exclusive QA invocation paths.
// Single task only. No persistent storage or reset operation.
class FixtureBootAttempt {
public:
    FixtureBootAttempt()=default;
    FixtureBootAttempt(const FixtureBootAttempt&)=delete;
    FixtureBootAttempt& operator=(const FixtureBootAttempt&)=delete;
    bool consume() {
        if (used_) return false;
        used_=true;
        return true;
    }
private:
    bool used_=false;
};
struct FixtureOwnerCheck {
    FixtureAdmissionCheck admission{};
    std::array<unsigned char,20> running_commit{};
};
// Offline integration owner. The check callback must independently
// establish live approval, identity, isolation and qualified time.
class FixtureTlsAdmissionOwner {
public:
    using Check=FixtureOwnerCheck (*)(void*);
    FixtureTlsAdmissionOwner(FixtureBootAttempt& boot,const FixtureApproval& expected,
        QualifiedTime& clock,Check check,void* context,
        FixtureTlsResources::Probe probe=nullptr,void* probe_context=nullptr)
        :boot_(boot),expected_(expected),clock_(clock),admission_(expected,clock),
         check_(check),context_(context),probe_(probe),probe_context_(probe_context) {}
    ~FixtureTlsAdmissionOwner() { close(); }
    FixtureTlsAdmissionOwner(const FixtureTlsAdmissionOwner&)=delete;
    FixtureTlsAdmissionOwner& operator=(const FixtureTlsAdmissionOwner&)=delete;
    FixtureHandshakeState start(const FixtureApproval& proposed,
                                const unsigned char* der,std::size_t size) {
        if (closed_ || attempted_) return deny();
        attempted_=true;
        if (!boot_.consume() || !check_) return deny();
        const auto evidence=check_(context_);
        if (evidence.running_commit!=expected_.commit ||
            !admission_.begin(proposed,evidence.admission)) return deny();
        // No caller-supplied alternative endpoint or certificate pins.
        session_.emplace(expected_.root,expected_.leaf,clock_,gate,now,this,
                         probe_,probe_context_);
        return finish(session_->start(expected_.port,der,size));
    }
    FixtureHandshakeState step() {
        if (closed_ || !session_) return deny();
        return finish(session_->step());
    }
    void close() {
        if (closed_) return;
        closed_=true;
        admission_.close();
        if (session_) session_->close();
    }
    FixtureTlsTiming timing() const { return session_?session_->timing():FixtureTlsTiming{}; }
    const FixtureTlsResources* resources() const {
        return session_?&session_->resources():nullptr;
    }
private:
    bool validate(const FixtureOwnerCheck& evidence) {
        if (closed_ || evidence.running_commit!=expected_.commit) {
            admission_.close();
            return false;
        }
        return admission_.live(evidence.admission);
    }
    static bool gate(void* p) {
        auto& self=*static_cast<FixtureTlsAdmissionOwner*>(p);
        return !self.closed_ && self.check_ &&
            self.validate(self.check_(self.context_));
    }
    static TimeCheck now(void* p) {
        auto& self=*static_cast<FixtureTlsAdmissionOwner*>(p);
        if (!self.check_) return {};
        auto evidence=self.check_(self.context_);
        // Preserve the raw time observation for cleanup telemetry, but
        // never authorize time from a revoked or mismatched snapshot.
        if (!self.validate(evidence)) evidence.admission.time.authorized=false;
        return evidence.admission.time;
    }
    FixtureHandshakeState deny() {
        close();
        return FixtureHandshakeState::denied;
    }
    FixtureHandshakeState finish(FixtureHandshakeState state) {
        if (state==FixtureHandshakeState::pending) return state;
        close();
        return state;
    }
    FixtureBootAttempt& boot_;
    const FixtureApproval expected_;
    QualifiedTime& clock_;
    FixtureTlsAdmission admission_;
    Check check_;
    void* context_;
    FixtureTlsResources::Probe probe_;
    void* probe_context_;
    std::optional<FixtureTlsLoopback> session_;
    bool attempted_=false,closed_=false;
};
}
