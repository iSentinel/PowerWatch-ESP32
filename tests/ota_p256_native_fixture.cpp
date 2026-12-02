#include "ota_p256.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace {
using Bytes=std::vector<unsigned char>;
Bytes read(const std::string& path) {
    std::ifstream file(path,std::ios::binary);
    assert(file);
    return Bytes(std::istreambuf_iterator<char>(file),{});
}
bool verify(const Bytes& raw,const Bytes& sig,const Bytes& key,const Bytes& pin) {
    return powerwatch::ota::verify_p256_v2(raw.data(),raw.size(),sig.data(),sig.size(),
                                          key.data(),key.size(),pin.data(),pin.size());
}
}
int main(int argc,char** argv) {
    assert(argc==2);
    const std::string root=argv[1];
    const auto raw=read(root+"/manifest"), sig=read(root+"/manifest.sig");
    const auto key=read(root+"/p256.der"), pin=read(root+"/pin");
    assert(verify(raw,sig,key,pin));
    auto changed=raw; changed.back()^=1;
    assert(!verify(changed,sig,key,pin));
    changed=sig; changed.back()^=1;
    assert(!verify(raw,changed,key,pin));
    changed=sig; changed.push_back(0);
    assert(!verify(raw,changed,key,pin));
    changed=sig; changed.pop_back();
    assert(!verify(raw,changed,key,pin));
    changed=pin; changed[0]^=1;
    assert(!verify(raw,sig,key,changed));
    assert(!verify(raw,sig,read(root+"/other.der"),pin));
    assert(!verify(raw,read(root+"/legacy.sig"),key,pin));
    assert(!verify(Bytes(2049,1),sig,key,pin));
    assert(!verify({},sig,key,pin));
    assert(!verify(raw,{},key,pin));
    assert(!verify(raw,Bytes{0x30,6,2,1,0,2,1,1},key,pin));
    assert(!verify(raw,Bytes{0x30,7,2,2,0,1,2,1,1},key,pin));
    std::puts("Native OTA P-256 v2 exact-byte authentication: PASS (13 cases)");
}
