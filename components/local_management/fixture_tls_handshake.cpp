#include "fixture_tls_handshake.hpp"

namespace powerwatch::management {
bool FixtureTlsHandshake::allowed(TimeCheck& check) {
    if (!gate_ || !now_ || !gate_(context_)) return false;
    check=now_(context_);
    const auto ms=check.local.monotonic_ms;
    if (!started_) { start_=last_=ms; started_=true; }
    if (ms<last_ || ms-start_>=budget_ms) return false;
    last_=ms;
    return clock_.trusted(check);
}
FixtureHandshakeState FixtureTlsHandshake::step() {
    if (state_!=FixtureHandshakeState::pending) return FixtureHandshakeState::denied;
    TimeCheck check{};
    if (!allowed(check) || steps_>=max_steps) {
        state_=FixtureHandshakeState::denied;
        return state_;
    }
    ++steps_;
    const int rc=mbedtls_ssl_handshake(&ssl_);
    if (!allowed(check)) state_=FixtureHandshakeState::denied;
    else if (!rc)
        state_=pin_.admitted(&ssl_,true,clock_,check)?
            FixtureHandshakeState::admitted:FixtureHandshakeState::denied;
    else if ((rc!=MBEDTLS_ERR_SSL_WANT_READ && rc!=MBEDTLS_ERR_SSL_WANT_WRITE) ||
             steps_>=max_steps) state_=FixtureHandshakeState::denied;
    return state_;
}
}
