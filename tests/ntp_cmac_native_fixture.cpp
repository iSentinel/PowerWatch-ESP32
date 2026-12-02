#include "ntp_cmac.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <string>

using namespace powerwatch;
int main(int argc,char** argv) {
    assert(argc==2);
    std::ifstream input(argv[1],std::ios::binary);
    assert(input);
    unsigned count=0,rejected=0;
    constexpr NtpKey key{0x2b,0x7e,0x15,0x16,0x28,0xae,0xd2,0xa6,
                         0xab,0xf7,0x15,0x88,0x09,0xcf,0x4f,0x3c};
    constexpr std::uint32_t id=0x01020304;
    NtpAuthenticatedPacket packet{};
    while (input.read(reinterpret_cast<char*>(packet.data()),packet.size())) {
        NtpHeader header{};
        assert(ntp_verify(packet,id,key,header));
        NtpAuthenticatedPacket encoded{};
        assert(ntp_seal(header,id,key,encoded) && encoded==packet);
        for (unsigned bit=0;bit<packet.size()*8;++bit) {
            auto bad=packet;
            bad[bit/8]^=static_cast<std::uint8_t>(1U<<(bit%8));
            assert(!ntp_verify(bad,id,key,header) && header==NtpHeader{});
            ++rejected;
        }
        auto wrong=key; wrong[0]^=1;
        assert(!ntp_verify(packet,id,wrong,header));
        assert(!ntp_verify(packet,id+1,key,header));
        assert(!ntp_verify(packet,0,key,header));
        assert(!ntp_seal(header,0,key,encoded) && encoded==NtpAuthenticatedPacket{});
        ++count;
    }
    assert(input.eof() && input.gcount()==0 && count==16);
    std::printf("RFC8573 CMAC: PASS (%u OpenSSL packets, %u bit mutations)\n",count,rejected);
}
