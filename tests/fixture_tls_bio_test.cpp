#include "fixture_tls_bio.hpp"
#include <array>
#include <cassert>
#include <cstdio>
using namespace powerwatch::management;
namespace {
struct Fixture {
    bool live=true,revoke=false;
    int result=1;
    unsigned calls=0;
    std::size_t size=0;
    std::array<unsigned char,2048> data{};
    FixtureTlsBio bio{[](void* p){return static_cast<Fixture*>(p)->live;},this};
    static int write(void* p,const unsigned char*,std::size_t n) {
        auto& f=*static_cast<Fixture*>(p);
        ++f.calls;
        f.size=n;
        if (f.revoke) f.live=false;
        return f.result;
    }
    static int read(void* p,unsigned char* data,std::size_t n) {
        if (n) data[0]=0x51;
        return write(p,data,n);
    }
    bool bind() { return bio.bind(this,write,read); }
    int send() { return FixtureTlsBio::send(&bio,data.data(),data.size()); }
    int receive() { return FixtureTlsBio::receive(&bio,data.data(),data.size()); }
};
void transfer() {
    Fixture f;
    assert(f.bind() && !f.bind());
    f.result=MBEDTLS_ERR_SSL_WANT_WRITE;
    assert(f.send()==f.result);
    assert(f.size==FixtureTlsBio::max_transfer);
    f.result=MBEDTLS_ERR_SSL_WANT_READ;
    assert(f.receive()==f.result);
    f.result=1;
    assert(f.send()==1 && f.receive()==1 && f.data[0]==0x51);
    f.bio.close();
    f.bio.close();
    assert(f.send()<0 && !f.bind() && f.calls==4);
}
void failures() {
    for (unsigned fault=0;fault<8;++fault) {
        Fixture f;
        if (fault==0) f.live=false;
        const bool bound=f.bind();
        assert(bound==(fault!=0));
        if (fault==1) f.live=false;
        if (fault==2) f.revoke=true;
        if (fault==3) f.result=1025;
        if (fault==4) f.result=0;
        if (fault==5) f.result=-42;
        if (fault==6) {
            assert(FixtureTlsBio::send(&f.bio,nullptr,1)<0);
        }
        if (fault==7) {
            assert(FixtureTlsBio::receive(&f.bio,f.data.data(),0)<0);
        }
        assert(f.send()<0);
        const auto calls=f.calls;
        f.live=true;
        assert(f.receive()<0 && f.calls==calls && !f.bind());
        assert(calls==((fault>=2 && fault<=5)?1U:0U));
    }
    Fixture eof;
    assert(eof.bind());
    eof.result=0;
    assert(eof.receive()==0 && eof.receive()<0 && eof.calls==1);
}
}
int main() {
    transfer(); failures();
    std::puts("QA fixture guarded BIO mock: PASS (bounded transfer, pending, revoke, EOF, terminal)");
}
