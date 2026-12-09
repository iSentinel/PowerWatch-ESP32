#include "fixture_tls_loopback.hpp"

namespace powerwatch::management {
TimeCheck FixtureTlsLoopback::shared_now(void* context) {
    auto& self=*static_cast<FixtureTlsLoopback*>(context);
    const auto check=self.now_?self.now_(self.context_):TimeCheck{};
    if (!self.now_ || !self.observe(check) || !self.timing_.within_budget) {
        self.revoked_=true;
        return {};
    }
    return check;
}
bool FixtureTlsLoopback::shared_gate(void* context) {
    return static_cast<FixtureTlsLoopback*>(context)->live();
}
bool FixtureTlsLoopback::sample() {
    return now_ && observe(now_(context_));
}
bool FixtureTlsLoopback::observe(TimeCheck check) {
    if (invalid_) return false;
    const auto ms=check.local.monotonic_ms;
    if (!seen_) {
        start_ms_=last_ms_=phase_ms_=ms;
        seen_=true;
    }
    if (ms<last_ms_) {
        invalid_=true;
        timing_.valid=false;
        timing_.within_budget=false;
        return false;
    }
    last_ms_=ms;
    timing_.total_ms=ms-start_ms_;
    timing_.valid=true;
    timing_.within_budget=timing_.total_ms<budget_ms;
    return true;
}
bool FixtureTlsLoopback::live() {
    if (closed_ || revoked_ || !sample() || !timing_.within_budget ||
        !gate_ || !gate_(context_) || !clock_.trusted(shared_now(this))) {
        revoked_=true;
        return false;
    }
    return true;
}
void FixtureTlsLoopback::advance(Phase phase) {
    if (sample()) {
        const auto elapsed=last_ms_-phase_ms_;
        switch (phase_) {
        case Phase::setup: timing_.setup_ms+=elapsed; break;
        case Phase::connect: timing_.connect_ms+=elapsed; break;
        case Phase::handshake: timing_.handshake_ms+=elapsed; break;
        case Phase::cleanup: timing_.cleanup_ms+=elapsed; break;
        }
        phase_ms_=last_ms_;
    }
    phase_=phase;
}
void FixtureTlsLoopback::close() {
    if (closed_) return;
    closed_=true;
    if (started_) advance(Phase::cleanup);
    tls_.close();
    if (started_) resources_.capture(FixtureResourcePhase::after_tls_release);
    socket_.close();
    if (started_) {
        resources_.capture(FixtureResourcePhase::after_cleanup);
        advance(Phase::cleanup);
        timing_.finished=true;
    }
}
FixtureHandshakeState FixtureTlsLoopback::finish(FixtureHandshakeState result) {
    close();
    if (result==FixtureHandshakeState::admitted && !revoked_ &&
        timing_.valid && timing_.within_budget && gate_ && gate_(context_) &&
        clock_.trusted(shared_now(this))) {
        // Account for the final authorization observation in cleanup.
        advance(Phase::cleanup);
        if (timing_.valid && timing_.within_budget) return result;
    }
    return FixtureHandshakeState::denied;
}
FixtureHandshakeState FixtureTlsLoopback::start(std::uint16_t port,
                                                 const unsigned char* der,std::size_t size) {
    if (started_ || closed_) return FixtureHandshakeState::denied;
    started_=true;
    if (!live() || port<1024) return finish(FixtureHandshakeState::denied);
    resources_.capture(FixtureResourcePhase::before_setup);
    if (!live() || !tls_.setup(der,size,&socket_,FixtureTlsSocket::send,
            FixtureTlsSocket::receive)) return finish(FixtureHandshakeState::denied);
    resources_.capture(FixtureResourcePhase::after_setup);
    advance(Phase::connect);
    if (!live() || socket_.start(port)==FixtureSocketState::denied)
        return finish(FixtureHandshakeState::denied);
    return FixtureHandshakeState::pending;
}
FixtureHandshakeState FixtureTlsLoopback::step() {
    if (!started_ || closed_) return FixtureHandshakeState::denied;
    if (!live()) return finish(FixtureHandshakeState::denied);
    const auto transport=socket_.step();
    if (transport==FixtureSocketState::pending) return FixtureHandshakeState::pending;
    if (transport==FixtureSocketState::denied) return finish(FixtureHandshakeState::denied);
    if (phase_==Phase::connect) {
        advance(Phase::handshake);
        resources_.capture(FixtureResourcePhase::before_handshake);
    }
    if (!live()) return finish(FixtureHandshakeState::denied);
    const auto result=tls_.step();
    if (result!=FixtureHandshakeState::pending) return finish(result);
    return result;
}
}
