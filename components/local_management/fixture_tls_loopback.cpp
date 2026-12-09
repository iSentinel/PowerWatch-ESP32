#include "fixture_tls_loopback.hpp"

namespace powerwatch::management {
void FixtureTlsLoopback::close() {
    if (closed_) return;
    closed_=true;
    tls_.close();
    socket_.close();
}
FixtureHandshakeState FixtureTlsLoopback::start(std::uint16_t port,
                                                 const unsigned char* der,std::size_t size) {
    if (started_ || closed_) return FixtureHandshakeState::denied;
    started_=true;
    if (port<1024 || !tls_.setup(der,size,&socket_,FixtureTlsSocket::send,
            FixtureTlsSocket::receive) || socket_.start(port)==FixtureSocketState::denied) {
        close();
        return FixtureHandshakeState::denied;
    }
    return FixtureHandshakeState::pending;
}
FixtureHandshakeState FixtureTlsLoopback::step() {
    if (!started_ || closed_) return FixtureHandshakeState::denied;
    const auto transport=socket_.step();
    if (transport==FixtureSocketState::pending) return FixtureHandshakeState::pending;
    if (transport==FixtureSocketState::denied) {
        close();
        return FixtureHandshakeState::denied;
    }
    const auto result=tls_.step();
    if (result!=FixtureHandshakeState::pending) close();
    return result;
}
}
