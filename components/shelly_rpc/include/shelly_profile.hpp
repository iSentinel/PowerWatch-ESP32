#pragma once
#include "shelly_transport.hpp"
#include <array>

namespace powerwatch {
using ShellyRecord = std::array<std::uint8_t,240>;

struct ShellyProfile {
    IPv4 target{};
    std::array<char,97> realm{};
    std::array<char,129> password{};
    bool valid=false;
    ShellyProfile() = default;
    ShellyProfile(const ShellyProfile&) = delete;
    ShellyProfile& operator=(const ShellyProfile&) = delete;
    ~ShellyProfile() { clear(); }
    void clear();
    ShellyAuth auth() const {
        return valid ? ShellyAuth{realm.data(),password.data(),true} : ShellyAuth{};
    }
};

bool decode_shelly_profile(const ShellyRecord& record,ShellyProfile& out);
// Requires initialized NVS; disabled/missing/mismatched records fail closed.
bool load_shelly_profile(bool admitted,const IPv4& target,ShellyProfile& out);
}
