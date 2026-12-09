#include "fixture_tls_socket.hpp"
#include <cassert>
#include <cstdio>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <unistd.h>
using namespace powerwatch;
using namespace powerwatch::management;
namespace {
using State=FixtureSocketState;
constexpr TimeAuthority authority{2,1};
struct Listener {
    int fd=::socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    std::uint16_t port=0;
    Listener() {
        assert(fd>=0);
        sockaddr_in address{};
        address.sin_family=AF_INET;
        address.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
        assert(!::bind(fd,reinterpret_cast<sockaddr*>(&address),sizeof(address)));
        assert(!::listen(fd,1));
        socklen_t size=sizeof(address);
        assert(!::getsockname(fd,reinterpret_cast<sockaddr*>(&address),&size));
        port=ntohs(address.sin_port);
    }
    ~Listener() { if(fd>=0) ::close(fd); }
    int accept_peer() {
        fd_set reads;
        FD_ZERO(&reads); FD_SET(fd,&reads);
        timeval timeout{1,0};
        assert(::select(fd+1,&reads,nullptr,nullptr,&timeout)==1);
        const int peer=::accept(fd,nullptr,nullptr);
        assert(peer>=0);
        timeval io{1,0};
        assert(!::setsockopt(peer,SOL_SOCKET,SO_RCVTIMEO,&io,sizeof(io)));
        assert(!::setsockopt(peer,SOL_SOCKET,SO_SNDTIMEO,&io,sizeof(io)));
        return peer;
    }
};
struct Fixture {
    QualifiedTime clock{authority};
    TimeCheck now{authority,{1796083200,1000},true};
    bool live=true;
    FixtureTlsSocket socket{clock,[](void* p){return static_cast<Fixture*>(p)->live;},
        [](void* p){return static_cast<Fixture*>(p)->now;},this};
    Fixture() { assert(clock.observe({authority,1,now.local,100,true},now)); }
    State connect(std::uint16_t port) {
        auto state=socket.start(port);
        for(unsigned i=0;i<1000 && state==State::pending;++i) {
            usleep(1000);
            state=socket.step();
        }
        return state;
    }
};
void roundtrip() {
    Listener listener;
    Fixture f;
    assert(f.connect(listener.port)==State::connected);
    const int peer=listener.accept_peer();
    unsigned char byte=0;
    assert(FixtureTlsSocket::receive(&f.socket,&byte,1)==MBEDTLS_ERR_SSL_WANT_READ);
    const unsigned char sent=0x51;
    assert(FixtureTlsSocket::send(&f.socket,&sent,1)==1);
    assert(::recv(peer,&byte,1,0)==1 && byte==sent);
    assert(::send(peer,&sent,1,0)==1);
    int result=MBEDTLS_ERR_SSL_WANT_READ;
    for(unsigned i=0;i<1000 && result==MBEDTLS_ERR_SSL_WANT_READ;++i) {
        result=FixtureTlsSocket::receive(&f.socket,&byte,1);
        if(result==MBEDTLS_ERR_SSL_WANT_READ) usleep(1000);
    }
    assert(result==1 && byte==sent);
    ::close(peer);
    result=MBEDTLS_ERR_SSL_WANT_READ;
    for(unsigned i=0;i<1000 && result==MBEDTLS_ERR_SSL_WANT_READ;++i) {
        result=FixtureTlsSocket::receive(&f.socket,&byte,1);
        if(result==MBEDTLS_ERR_SSL_WANT_READ) usleep(1000);
    }
    assert(!result);
    assert(f.socket.step()==State::denied);
    assert(f.socket.start(listener.port)==State::denied);
    f.socket.close();
}
void failures() {
    Fixture invalid;
    assert(invalid.socket.start(0)==State::denied);
    for(unsigned fault=0;fault<4;++fault) {
        Listener listener;
        Fixture f;
        if(fault==0) {
            f.live=false;
            assert(f.connect(listener.port)==State::denied);
            continue;
        }
        assert(f.connect(listener.port)==State::connected);
        const int peer=listener.accept_peer();
        if(fault==1) f.live=false;
        if(fault==2) f.now.local.monotonic_ms+=10000;
        if(fault==3) --f.now.local.monotonic_ms;
        const unsigned char byte=1;
        assert(FixtureTlsSocket::send(&f.socket,&byte,1)<0);
        assert(f.socket.step()==State::denied);
        unsigned char received=0;
        assert(::recv(peer,&received,1,0)==0);
        ::close(peer);
    }
}
}
int main() {
    roundtrip(); failures();
    std::puts("QA fixture loopback socket: PASS (nonblocking, peer, EOF, deadline, revoke)");
}
