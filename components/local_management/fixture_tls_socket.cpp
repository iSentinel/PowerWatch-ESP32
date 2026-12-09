#include "fixture_tls_socket.hpp"
#include "fixture_tls_bio.hpp"
#include <cerrno>
#include <fcntl.h>
#ifdef ESP_PLATFORM
#include "lwip/sockets.h"
#define PW_SOCKET(name) ::lwip_##name
#else
#include <sys/socket.h>
#include <sys/select.h>
#include <netinet/in.h>
#include <unistd.h>
#define PW_SOCKET(name) ::name
#endif

namespace powerwatch::management {
FixtureTlsSocket::~FixtureTlsSocket() { close(); }
void FixtureTlsSocket::close() {
    closed_=true;
    connected_=false;
    if (fd_>=0) {
        const int owned=fd_;
        fd_=-1;
        PW_SOCKET(close)(owned);
    }
}
FixtureSocketState FixtureTlsSocket::deny() {
    close();
    return FixtureSocketState::denied;
}
bool FixtureTlsSocket::allowed() {
    if (closed_ || !gate_ || !now_ || !gate_(context_)) return false;
    const auto check=now_(context_);
    const auto ms=check.local.monotonic_ms;
    if (!seen_) { start_ms_=last_ms_=ms; seen_=true; }
    if (ms<last_ms_ || ms-start_ms_>=budget_ms) return false;
    last_ms_=ms;
    return clock_.trusted(check);
}
bool FixtureTlsSocket::exact_peer() const {
    sockaddr_in peer{};
    socklen_t size=sizeof(peer);
    return !PW_SOCKET(getpeername)(fd_,reinterpret_cast<sockaddr*>(&peer),&size) &&
        size==sizeof(peer) && peer.sin_family==AF_INET &&
        peer.sin_addr.s_addr==htonl(INADDR_LOOPBACK) && peer.sin_port==htons(port_);
}
FixtureSocketState FixtureTlsSocket::start(std::uint16_t port) {
    if (attempted_ || closed_) return FixtureSocketState::denied;
    attempted_=true;
    if (port<1024 || !allowed()) return deny();
    port_=port;
    fd_=PW_SOCKET(socket)(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    if (fd_<0) return deny();
    if (fd_>=FD_SETSIZE) return deny();
    if (PW_SOCKET(fcntl)(fd_,F_SETFL,O_NONBLOCK)<0 || !allowed()) return deny();
    sockaddr_in address{};
    address.sin_family=AF_INET;
    address.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
    address.sin_port=htons(port_);
    const int result=PW_SOCKET(connect)(fd_,reinterpret_cast<sockaddr*>(&address),sizeof(address));
    const int error=errno;
    if (!allowed()) return deny();
    if (!result) {
        if (!exact_peer() || !allowed()) return deny();
        connected_=true;
        return FixtureSocketState::connected;
    }
    if (error!=EINPROGRESS && error!=EWOULDBLOCK) return deny();
    return FixtureSocketState::pending;
}
FixtureSocketState FixtureTlsSocket::step() {
    if (fd_<0 || !allowed()) return deny();
    if (connected_) return FixtureSocketState::connected;
    fd_set writes,errors;
    FD_ZERO(&writes); FD_ZERO(&errors);
    FD_SET(fd_,&writes); FD_SET(fd_,&errors);
    timeval timeout{};
    const int result=PW_SOCKET(select)(fd_+1,nullptr,&writes,&errors,&timeout);
    if (!allowed() || result<0) return deny();
    if (!result) return FixtureSocketState::pending;
    int error=0;
    socklen_t size=sizeof(error);
    if (PW_SOCKET(getsockopt)(fd_,SOL_SOCKET,SO_ERROR,&error,&size) ||
        size!=sizeof(error) || error || !FD_ISSET(fd_,&writes) ||
        !exact_peer() || !allowed()) return deny();
    connected_=true;
    return FixtureSocketState::connected;
}
int FixtureTlsSocket::transfer(unsigned char* out,const unsigned char* in,std::size_t size) {
    if (!connected_ || (!out && !in) || !size ||
        size>FixtureTlsBio::max_transfer || !allowed()) { close(); return -1; }
    int flags=0;
#ifdef MSG_NOSIGNAL
    flags=MSG_NOSIGNAL;
#endif
    const auto result=out?PW_SOCKET(recv)(fd_,out,size,0): PW_SOCKET(send)(fd_,in,size,flags);
    const int error=errno;
    if (!allowed()) { close(); return -1; }
    if (result<0 && (error==EAGAIN || error==EWOULDBLOCK))
        return out?MBEDTLS_ERR_SSL_WANT_READ:MBEDTLS_ERR_SSL_WANT_WRITE;
    if (result>0 && static_cast<std::size_t>(result)<=size)
        return static_cast<int>(result);
    close();
    return out && !result?0:-1;
}
int FixtureTlsSocket::send(void* self,const unsigned char* data,std::size_t size) {
    return self?static_cast<FixtureTlsSocket*>(self)->transfer(nullptr,data,size):-1;
}
int FixtureTlsSocket::receive(void* self,unsigned char* data,std::size_t size) {
    return self?static_cast<FixtureTlsSocket*>(self)->transfer(data,nullptr,size):-1;
}
}

#undef PW_SOCKET
