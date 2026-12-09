#pragma once
#include "fixture_tls_pin.hpp"

namespace powerwatch::management {
enum class FixtureHandshakeState { pending, admitted, denied };

// Single-use cooperative handshake driver. Caller exclusively owns a fresh
// SSL context, configured pin callback and nonblocking BIO for this lifetime.
// No application writes, sockets, sleeps or implicit retry after terminal state.
class FixtureTlsHandshake {
public:
    using Gate=bool (*)(void*);
    using Now=TimeCheck (*)(void*);
    static constexpr std::uint64_t budget_ms=10000;
    static constexpr unsigned max_steps=128;
    FixtureTlsHandshake(mbedtls_ssl_context& ssl,FixtureTlsPin& pin,
                        QualifiedTime& clock,Gate gate,Now now,void* context)
        :ssl_(ssl),pin_(pin),clock_(clock),gate_(gate),now_(now),context_(context) {}
    FixtureTlsHandshake(const FixtureTlsHandshake&)=delete;
    FixtureTlsHandshake& operator=(const FixtureTlsHandshake&)=delete;
    FixtureHandshakeState step();
private:
    bool allowed(TimeCheck& check);
    mbedtls_ssl_context& ssl_;
    FixtureTlsPin& pin_;
    QualifiedTime& clock_;
    Gate gate_;
    Now now_;
    void* context_;
    std::uint64_t start_=0,last_=0;
    unsigned steps_=0;
    bool started_=false;
    FixtureHandshakeState state_=FixtureHandshakeState::pending;
};
}
