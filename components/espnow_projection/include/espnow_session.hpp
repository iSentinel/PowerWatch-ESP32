#pragma once
#include "espnow_receiver.hpp"

namespace powerwatch::espnow {
// Reviewed persistent epoch watermark, supplied by the exclusive owner.
// The store must independently establish durability and rollback protection.
struct SessionScope {
    std::uint64_t source=0,peer=0,revision=0;
};
struct SessionCheckpoint {
    SessionScope scope{};
    std::uint64_t epoch=0;
};
struct SessionEvidence {
    ReceiveAdmission gate{};
    bool fresh_epoch_verified=false;
};
enum class SessionState { idle, pending, active, locked };

// One session per instance. No storage I/O, cryptography or radio operations.
class SessionAdmission {
public:
    SessionAdmission(SessionScope expected,SessionCheckpoint loaded,
                     bool store_verified);
    SessionAdmission(const SessionAdmission&)=delete;
    SessionAdmission& operator=(const SessionAdmission&)=delete;
    bool propose(SessionEvidence evidence,SessionCheckpoint& next);
    bool confirm(SessionCheckpoint readback,bool durable_confirmed);
    bool binding(PeerBinding& out) const;
    void revoke();
    SessionState state() const { return state_; }
private:
    const SessionScope scope_;
    std::uint64_t epoch_=0;
    std::uint64_t pending_=0;
    SessionState state_=SessionState::locked;
};
static_assert(sizeof(SessionAdmission)<=64);
}
