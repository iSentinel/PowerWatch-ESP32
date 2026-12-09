#include "fixture_tls_plan.hpp"
#include <cassert>
#include <cstdio>
#include <iostream>
#include <string>
using namespace powerwatch::management;
template<std::size_t N>
void emit(const std::array<unsigned char,N>& bytes) {
    for (const auto value:bytes) std::printf("%02x",static_cast<unsigned>(value));
    std::puts("");
}
int main(int argc,char** argv) {
    assert(argc==2);
    const std::string hex=argv[1];
    assert(hex.size()==64);
    std::array<unsigned char,32> reviewed{};
    for (std::size_t i=0;i<reviewed.size();++i)
        reviewed[i]=static_cast<unsigned char>(std::stoul(hex.substr(2*i,2),nullptr,16));
    std::string input;
    char ch=0;
    while (input.size()<4097 && std::cin.get(ch)) input.push_back(ch);
    FixtureApproval out{};
    out.port=8443;
    if (!parse_fixture_tls_plan(input,reviewed,out)) {
        assert(out==FixtureApproval{});
        return 1;
    }
    emit(out.plan); emit(out.board); emit(out.boot); emit(out.commit);
    emit(out.root); emit(out.leaf);
    std::printf("%u\n%llu\n%llu\n",static_cast<unsigned>(out.port),
        static_cast<unsigned long long>(out.not_before_ms),
        static_cast<unsigned long long>(out.expires_ms));
}
