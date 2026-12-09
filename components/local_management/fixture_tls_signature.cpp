#include "fixture_tls_signature.hpp"
#include "p256_exact.hpp"

namespace powerwatch::management {
bool authenticate_fixture_tls_plan(std::string_view bytes,
    const std::array<unsigned char,32>& reviewed,
    const unsigned char* signature,std::size_t signature_size,
    const unsigned char* key,std::size_t key_size,
    const std::array<unsigned char,32>& trusted_key,FixtureApproval& output) {
    output={};
    FixtureApproval parsed{};
    if (!parse_fixture_tls_plan(bytes,reviewed,parsed)) return false;
    constexpr char domain[]="PowerWatch TLS fixture approval P256 v1";
    if (!crypto::verify_exact_p256(domain,sizeof(domain),4096,
        reinterpret_cast<const unsigned char*>(bytes.data()),bytes.size(),
        signature,signature_size,key,key_size,trusted_key.data(),trusted_key.size()))
        return false;
    output=parsed;
    return true;
}
}
