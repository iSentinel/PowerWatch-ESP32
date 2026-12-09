#include "fixture_tls_trust.hpp"

namespace powerwatch::management {
bool FixtureTlsTrust::authenticate(const FixtureTrustObservation& observation,
    std::string_view bytes,const std::array<unsigned char,32>& reviewed,
    const unsigned char* signature,std::size_t signature_size,
    const unsigned char* key,std::size_t key_size,FixtureApproval& output) {
    output={};
    FixtureApproval parsed{};
    if (!check(observation) ||
        !authenticate_fixture_tls_plan(bytes,reviewed,signature,signature_size,
            key,key_size,expected_.owner_key,parsed) ||
        parsed.board!=expected_.board) {
        revoke();
        return false;
    }
    output=parsed;
    return true;
}
}
