#pragma once
#include "qualified_time.hpp"
#include <array>

namespace powerwatch::management {
// This is a boot-local policy, not an authenticator. A future exclusive
// owner must independently verify the approval and the observed identity.
struct FixtureApproval {
    std::array<unsigned char,32> plan{},root{},leaf{};
    std::array<unsigned char,20> commit{};
    std::array<unsigned char,16> board{},boot{};
    std::uint16_t port=0;
    std::uint64_t not_before_ms=0,expires_ms=0;

    bool operator==(const FixtureApproval& other) const {
        return plan==other.plan && root==other.root && leaf==other.leaf &&
            commit==other.commit && board==other.board && boot==other.boot &&
            port==other.port && not_before_ms==other.not_before_ms &&
            expires_ms==other.expires_ms;
    }
};
struct FixtureAdmissionCheck {
    std::array<unsigned char,16> board{},boot{};
    bool approval_verified=false,isolated=false,disarmed_profile=false;
    TimeCheck time{};
};
class FixtureTlsAdmission {
public:
    static constexpr std::uint64_t max_window_ms=60000;
    FixtureTlsAdmission(const FixtureApproval& expected,QualifiedTime& clock)
        :expected_(expected),clock_(clock) {}
    FixtureTlsAdmission(const FixtureTlsAdmission&)=delete;
    FixtureTlsAdmission& operator=(const FixtureTlsAdmission&)=delete;

    // Consume the attempt even on failure. No second begin in this object.
    bool begin(const FixtureApproval& proposed,FixtureAdmissionCheck check) {
        if (attempted_) { close(); return false; }
        attempted_=true;
        active_=valid_plan() && expected_==proposed;
        return live(check);
    }
    bool live(FixtureAdmissionCheck check) {
        const auto now=check.time.local.monotonic_ms;
        if (!active_ || !check.approval_verified || !check.isolated ||
            !check.disarmed_profile || check.board!=expected_.board ||
            check.boot!=expected_.boot || now<expected_.not_before_ms ||
            now>=expected_.expires_ms || (seen_ && now<last_) ||
            !clock_.trusted(check.time)) {
            close();
            return false;
        }
        seen_=true;
        last_=now;
        return true;
    }
    void close() { attempted_=true; active_=false; }
private:
    template<std::size_t N>
    static bool nonzero(const std::array<unsigned char,N>& bytes) {
        for (const auto byte:bytes) if (byte) return true;
        return false;
    }
    bool valid_plan() const {
        const auto& p=expected_;
        return nonzero(p.plan) && nonzero(p.root) && nonzero(p.leaf) &&
            p.root!=p.leaf && nonzero(p.commit) && nonzero(p.board) &&
            nonzero(p.boot) && p.port>=1024 &&
            p.expires_ms>p.not_before_ms &&
            p.expires_ms-p.not_before_ms<=max_window_ms;
    }
    const FixtureApproval expected_;
    QualifiedTime& clock_;
    std::uint64_t last_=0;
    bool seen_=false,attempted_=false,active_=false;
};
}
