#pragma once
#include "fixture_boot_codec.hpp"

namespace powerwatch::management {
// Backend contract: an exclusive caller-owned transaction; no retries.
// Commit success is backend evidence, not proof of physical durability.
class FixtureBootStore {
public:
    virtual ~FixtureBootStore()=default;
    virtual bool read(FixtureBootBytes& out)=0;
    virtual bool write(const FixtureBootBytes& next)=0;
    virtual bool commit()=0;
    // Terminal release, never commit or claim rollback of a staged write.
    virtual void abort()=0;
};
struct FixtureStoreCheck {
    FixtureTrustObservation identity{};
    bool exclusive=false,storage_verified=false;
};
enum class FixtureStoreResult { denied,uncertain,confirmed };
class FixtureBootTransaction {
public:
    using Check=FixtureStoreCheck (*)(void*);
    FixtureBootTransaction(const FixtureBootRecord& reviewed,FixtureTlsTrust& trust,
        FixtureBootStore& store,Check check,void* context)
        :epoch_(reviewed,trust),trust_(trust),store_(store),check_(check),context_(context) {}
    FixtureBootTransaction(const FixtureBootTransaction&)=delete;
    FixtureBootTransaction& operator=(const FixtureBootTransaction&)=delete;
    FixtureStoreResult advance(const std::array<unsigned char,8>& entropy,
        bool entropy_qualified,FixtureBootEpoch::BootId& boot);
private:
    bool live();
    FixtureStoreResult fail(FixtureStoreResult result);
    FixtureBootEpoch epoch_;
    FixtureTlsTrust& trust_;
    FixtureBootStore& store_;
    Check check_;
    void* context_;
    FixtureStoreCheck evidence_{};
    bool attempted_=false;
};
}
