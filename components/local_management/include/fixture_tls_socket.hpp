#pragma once
#include "fixture_tls_handshake.hpp"

namespace powerwatch::management {
enum class FixtureSocketState { pending, connected, denied };

// Single-use QA transport restricted to IPv4 loopback, no DNS or LAN.
// The caller supplies independently qualified time and owns the task.
class FixtureTlsSocket {
public:
    using Gate=FixtureTlsHandshake::Gate;
    using Now=FixtureTlsHandshake::Now;
    static constexpr std::uint64_t budget_ms=10000;
    FixtureTlsSocket(QualifiedTime& clock,Gate gate,Now now,void* context)
        :clock_(clock),gate_(gate),now_(now),context_(context) {}
    ~FixtureTlsSocket();
    FixtureTlsSocket(const FixtureTlsSocket&)=delete;
    FixtureTlsSocket& operator=(const FixtureTlsSocket&)=delete;
    FixtureSocketState start(std::uint16_t port);
    FixtureSocketState step();
    static int send(void* self,const unsigned char* data,std::size_t size);
    static int receive(void* self,unsigned char* data,std::size_t size);
    void close();
private:
    bool allowed();
    bool exact_peer() const;
    FixtureSocketState deny();
    int transfer(unsigned char* out,const unsigned char* in,std::size_t size);
    QualifiedTime& clock_;
    Gate gate_;
    Now now_;
    void* context_;
    int fd_=-1;
    std::uint16_t port_=0;
    std::uint64_t start_ms_=0,last_ms_=0;
    bool seen_=false,attempted_=false,closed_=false,connected_=false;
};
}
