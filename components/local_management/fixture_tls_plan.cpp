#include "fixture_tls_plan.hpp"
#include "mbedtls/sha256.h"
#include <limits>

namespace powerwatch::management {
namespace {
class Cursor {
public:
    explicit Cursor(std::string_view input):input_(input) {}
    bool take(std::string_view literal) {
        if (input_.substr(0,literal.size())!=literal) return false;
        input_.remove_prefix(literal.size());
        return true;
    }
    template<std::size_t N>
    bool hex(std::array<unsigned char,N>& out) {
        if (!take("\"") || input_.size()<N*2) return false;
        unsigned present=0;
        for (std::size_t i=0;i<N;++i) {
            const int hi=nibble(input_[2*i]),lo=nibble(input_[2*i+1]);
            if (hi<0 || lo<0) return false;
            out[i]=static_cast<unsigned char>(hi*16+lo);
            present|=out[i];
        }
        input_.remove_prefix(N*2);
        return present && take("\"");
    }
    bool number(std::uint64_t& out) {
        if (input_.empty() || !digit(input_.front())) return false;
        if (input_.front()=='0' && input_.size()>1 && digit(input_[1])) return false;
        out=0;
        while (!input_.empty() && digit(input_.front())) {
            const unsigned value=static_cast<unsigned>(input_.front()-'0');
            if (out>(std::numeric_limits<std::uint64_t>::max()-value)/10) return false;
            out=out*10+value;
            input_.remove_prefix(1);
        }
        return true;
    }
    bool empty() const { return input_.empty(); }
private:
    static bool digit(char c) { return c>='0' && c<='9'; }
    static int nibble(char c) {
        if (digit(c)) return c-'0';
        return c>='a' && c<='f'?c-'a'+10:-1;
    }
    std::string_view input_;
};
bool fields(std::string_view bytes,FixtureApproval& plan) {
    Cursor c(bytes);
    std::uint64_t port=0;
    if (!c.take("{\"board\":") || !c.hex(plan.board) ||
        !c.take(",\"boot\":") || !c.hex(plan.boot) ||
        !c.take(",\"commit\":") || !c.hex(plan.commit) ||
        !c.take(",\"expires_ms\":") || !c.number(plan.expires_ms) ||
        !c.take(",\"leaf\":") || !c.hex(plan.leaf) ||
        !c.take(",\"not_before_ms\":") || !c.number(plan.not_before_ms) ||
        !c.take(",\"port\":") || !c.number(port) ||
        !c.take(",\"root\":") || !c.hex(plan.root) ||
        !c.take(",\"schema\":1,\"scope\":\"ONE_BOOT_LOOPBACK_TLS_HANDSHAKE_ONLY\"}\n") ||
        !c.empty()) return false;
    if (port<1024 || port>65535 || plan.root==plan.leaf ||
        plan.expires_ms<=plan.not_before_ms ||
        plan.expires_ms-plan.not_before_ms>FixtureTlsAdmission::max_window_ms) return false;
    plan.port=static_cast<std::uint16_t>(port);
    return true;
}
}
bool parse_fixture_tls_plan(std::string_view bytes,
    const std::array<unsigned char,32>& reviewed,FixtureApproval& output) {
    output={};
    if (bytes.empty() || bytes.size()>4096) return false;
    FixtureApproval parsed{};
    const auto* data=reinterpret_cast<const unsigned char*>(bytes.data());
    if (mbedtls_sha256(data,bytes.size(),parsed.plan.data(),0) || parsed.plan!=reviewed ||
        !fields(bytes,parsed)) return false;
    output=parsed;
    return true;
}
}
