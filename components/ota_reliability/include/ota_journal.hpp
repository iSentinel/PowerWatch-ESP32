#pragma once
#include <array>
#include <cstdint>

namespace powerwatch::ota {
enum class JournalStage : std::uint8_t { Stable=1, Prepared=2, Approved=3 };
struct ReleaseIdentity {
    std::array<std::uint16_t,3> version{};
    std::uint8_t slot{};
    std::uint64_t sequence{};
    std::array<std::uint8_t,32> sha256{};
};
struct OtaJournal {
    JournalStage stage{};
    ReleaseIdentity confirmed{};
    ReleaseIdentity candidate{};
};
using JournalRecord = std::array<std::uint8_t,108>;
// Pure codec. CRC is not authentication or proof of durability.
bool valid_identity(const ReleaseIdentity& identity) noexcept;
bool valid_journal(const OtaJournal& journal) noexcept;
bool encode_journal(const OtaJournal& journal, JournalRecord& out) noexcept;
bool decode_journal(const JournalRecord& record, OtaJournal& out) noexcept;
}
