#pragma once
#include "fixture_tls_trust.hpp"
#include <limits>

namespace powerwatch::management {
// Logical persistent boot watermark. No storage or entropy implementation.
// Independently verified floor and durable receipt are mandatory inputs.
struct FixtureBootRecord {
    FixtureTrustBinding trust{};
    std::uint64_t sequence=0;
    std::array<unsigned char,8> entropy{};
    bool operator==(const FixtureBootRecord& other) const {
        return trust==other.trust && sequence==other.sequence &&
            entropy==other.entropy;
    }
};
struct FixtureBootObservation {
    FixtureBootRecord stored{};
    bool present=false,storage_verified=false,exclusive=false;
};
class FixtureBootEpoch {
public:
    using BootId=std::array<unsigned char,16>;
    FixtureBootEpoch(const FixtureBootRecord& reviewed,FixtureTlsTrust& trust)
        :reviewed_(reviewed),trust_(trust) {}
    FixtureBootEpoch(const FixtureBootEpoch&)=delete;
    FixtureBootEpoch& operator=(const FixtureBootEpoch&)=delete;
    bool prepare(const FixtureBootObservation& current,const FixtureTrustObservation& identity,
                 const std::array<unsigned char,8>& entropy,bool entropy_qualified,
                 FixtureBootRecord& proposal) {
        proposal={};
        if (attempted_) return deny();
        attempted_=true;
        if (!trust_.check(identity) || !current.present || !current.storage_verified ||
            !current.exclusive || !(current.stored==reviewed_) ||
            !(reviewed_.trust==identity.stored) || !valid_record(reviewed_) ||
            reviewed_.sequence==std::numeric_limits<std::uint64_t>::max() ||
            !entropy_qualified || !nonzero(entropy) || entropy==reviewed_.entropy)
            return deny();
        next_={reviewed_.trust,reviewed_.sequence+1,entropy};
        pending_=true;
        proposal=next_;
        return true;
    }
    bool confirm(const FixtureBootObservation& receipt,const FixtureTrustObservation& identity,
                 bool durable,BootId& boot) {
        boot={};
        if (!pending_ || !durable || !receipt.present || !receipt.storage_verified ||
            !receipt.exclusive || !(receipt.stored==next_) ||
            !(identity.stored==next_.trust) || !trust_.check(identity)) return deny();
        pending_=false;
        // Big-endian sequence and qualified fresh entropy; never wrap.
        for (std::size_t i=0;i<8;++i) {
            boot[i]=static_cast<unsigned char>(next_.sequence>>(56-8*i));
            boot[8+i]=next_.entropy[i];
        }
        return true;
    }
    void close() { attempted_=true; pending_=false; next_={}; }
private:
    static bool nonzero(const std::array<unsigned char,8>& value) {
        for (auto byte:value) if (byte) return true;
        return false;
    }
    static bool valid_record(const FixtureBootRecord& record) {
        return record.sequence?nonzero(record.entropy):!nonzero(record.entropy);
    }
    bool deny() { close(); return false; }
    const FixtureBootRecord reviewed_;
    FixtureTlsTrust& trust_;
    FixtureBootRecord next_{};
    bool attempted_=false,pending_=false;
};
}
