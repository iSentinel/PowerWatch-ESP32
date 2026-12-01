#pragma once
#include "ha_connection.hpp"

namespace powerwatch::ha {
enum class RetirementStep { stopped, outbox_empty, unregistered, callbacks_drained, destroyed };
enum class RetirementState { awaiting, complete, rejected };

// Ordered receipts for planned retirement only. These do not call SDK
// APIs or prove the facts. The exclusive transport owner must establish
// each fact, keep callback storage alive, and report failure on uncertainty.
class MqttRetirement {
public:
    explicit MqttRetirement(ConnectionOwner& owner)
        :owner_(owner),generation_(owner.generation()) {}
    MqttRetirement(const MqttRetirement&)=delete;
    MqttRetirement& operator=(const MqttRetirement&)=delete;
    bool observe(std::uint64_t generation,RetirementStep step,bool confirmed) {
        if(state_!=RetirementState::awaiting) return false;
        if(!generation_ || generation!=generation_ ||
           owner_.generation()!=generation_ ||
           owner_.state()!=ConnectionState::cleanup || !owner_.offline_confirmed() ||
           !confirmed || static_cast<unsigned>(step)!=next_) return reject();
        if(step==RetirementStep::destroyed) {
            if(!owner_.retired(true)) return reject();
            state_=RetirementState::complete;
        } else ++next_;
        return true;
    }
    void cancel() {
        if(state_==RetirementState::awaiting) reject();
    }
    RetirementState state() const { return state_; }
private:
    bool reject() {
        state_=RetirementState::rejected;
        if(owner_.generation()==generation_ && owner_.state()==ConnectionState::cleanup)
            owner_.retired(false);
        return false;
    }
    ConnectionOwner& owner_;
    const std::uint64_t generation_;
    unsigned next_=0;
    RetirementState state_=RetirementState::awaiting;
};
}
