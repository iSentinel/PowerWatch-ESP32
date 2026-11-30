#include "icmp_packet.hpp"
#include <cassert>
#include <cstdio>
#include <algorithm>

using namespace powerwatch;
int main() {
    const IPv4 target{192,168,1,10};
    assert(private_target(target));
    assert(private_target({10,0,0,1}));
    assert(private_target({172,31,0,1}));
    assert(!private_target({172,32,0,1}));
    assert(!private_target({8,8,8,8}));
    assert(!private_target({192,168,1,255}));
    assert(!private_target({10,0,0,0}));
    const auto request = make_echo(0x12345678, 0xabcdef0123456789ULL);
    assert(checksum(request.data(), request.size()) == 0);
    assert(request[0] == 8 && request[4] == 0x12 && request[15] == 0x89);
    std::array<std::uint8_t, 36> response{};
    response[0] = 0x45;
    response[3] = response.size();
    response[9] = 1;
    std::copy(target.begin(), target.end(), response.begin()+12);
    std::copy(request.begin(), request.end(), response.begin()+20);
    response[20] = response[22] = response[23] = 0;
    const auto sum = checksum(response.data()+20, 16);
    response[22] = sum >> 8; response[23] = sum & 255;
    assert(echo_matches(response.data(), response.size(), target, request));
    assert(!echo_matches(response.data(), 19, target, request));
    assert(!echo_matches(response.data(), 35, target, request));
    assert(!echo_matches(response.data(), 36, {192,168,1,11}, request));
    assert(!echo_matches(response.data(), 36, target, make_echo(1, 2)));
    response[6] = 0x20;
    assert(!echo_matches(response.data(), 36, target, request));
    response[6] = 0;
    response[0] = 0x4f;
    assert(!echo_matches(response.data(), 36, target, request));
    response[0] = 0x45;
    response[35] ^= 1;
    assert(!echo_matches(response.data(), 36, target, request));
    assert(!echo_matches(nullptr, 36, target, request));
    std::puts("ICMP packet policy: PASS (18 cases)");
}
