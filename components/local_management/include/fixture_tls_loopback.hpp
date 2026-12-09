#pragma once
#include "fixture_tls_context.hpp"
#include "fixture_tls_socket.hpp"

namespace powerwatch::management {
// Own both QA resources. No application I/O or caller-visible SSL/socket handle.
class FixtureTlsLoopback {
public:
    FixtureTlsLoopback(const FixtureTlsPin::Digest& root,const FixtureTlsPin::Digest& leaf,
        QualifiedTime& clock,FixtureTlsHandshake::Gate gate,
        FixtureTlsHandshake::Now now,void* context)
        :socket_(clock,gate,now,context),tls_(root,leaf,clock,gate,now,context) {}
    ~FixtureTlsLoopback() { close(); }
    FixtureTlsLoopback(const FixtureTlsLoopback&)=delete;
    FixtureTlsLoopback& operator=(const FixtureTlsLoopback&)=delete;
    FixtureHandshakeState start(std::uint16_t port,const unsigned char* der,std::size_t size);
    FixtureHandshakeState step();
    void close();
private:
    FixtureTlsSocket socket_;
    FixtureTlsContext tls_;
    bool started_=false,closed_=false;
};
}
