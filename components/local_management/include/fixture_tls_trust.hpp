#pragma once
#include "fixture_tls_signature.hpp"

namespace powerwatch::management {
// Separate TLS approval key namespace; never derived from OTA or TLS CA.
// Expected identity must be supplied by an independently trusted source.
struct FixtureTrustBinding {
    std::array<unsigned char,16> board{};
    std::array<unsigned char,32> owner_key{};
    std::uint64_t generation=0;
    bool operator==(const FixtureTrustBinding& other) const {
        return board==other.board && owner_key==other.owner_key &&
            generation==other.generation;
    }
};
struct FixtureTrustObservation {
    FixtureTrustBinding stored{};
    std::array<unsigned char,16> observed_board{};
    bool present=false,storage_verified=false,identity_verified=false;
};
class FixtureTlsTrust {
public:
    explicit FixtureTlsTrust(const FixtureTrustBinding& expected):expected_(expected) {}
    FixtureTlsTrust(const FixtureTlsTrust&)=delete;
    FixtureTlsTrust& operator=(const FixtureTlsTrust&)=delete;
    bool check(const FixtureTrustObservation& observation) {
        if (revoked_ || !valid() || !observation.present ||
            !observation.storage_verified || !observation.identity_verified ||
            !(observation.stored==expected_) ||
            observation.observed_board!=expected_.board) {
            revoked_=true;
            return false;
        }
        return true;
    }
    // No key installation, storage write, rotation or fallback.
    bool authenticate(const FixtureTrustObservation& observation,std::string_view bytes,
        const std::array<unsigned char,32>& reviewed,
        const unsigned char* signature,std::size_t signature_size,
        const unsigned char* key,std::size_t key_size,FixtureApproval& output);
    void revoke() { revoked_=true; }
private:
    template<std::size_t N>
    static bool nonzero(const std::array<unsigned char,N>& value) {
        for (auto byte:value) if (byte) return true;
        return false;
    }
    bool valid() const {
        return expected_.generation && nonzero(expected_.board) && nonzero(expected_.owner_key);
    }
    const FixtureTrustBinding expected_;
    bool revoked_=false;
};
}
