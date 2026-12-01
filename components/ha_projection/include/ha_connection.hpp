#pragma once
#include "ha_periodic.hpp"
#include <algorithm>
#include <limits>
#include <optional>

namespace powerwatch::ha {
// Evidence supplied by an independently qualified transport owner.
// This class does not establish any of these properties itself.
struct ConnectionAdmission {
    bool enabled=false,network=false,broker_verified=false,identity_exclusive=false;
    bool will_configured=false;
    bool allowed() const {
        return enabled && network && broker_verified && identity_exclusive &&
            will_configured;
    }
};
enum class ConnectionState { unconfigured, idle, starting, online, cleanup, locked };

// Single owner, no sockets, boot-local generation. All paths after a
// connection reservation require confirmed cleanup before reuse.
class ConnectionOwner {
public:
    ConnectionOwner()=default;
    ConnectionOwner(const ConnectionOwner&)=delete;
    ConnectionOwner& operator=(const ConnectionOwner&)=delete;
    bool configure(std::string_view id) {
        Message probe{};
        if(state_!=ConnectionState::unconfigured || !availability(id,false,probe))
            return false;
        std::copy(id.begin(),id.end(),id_.begin());
        state_=ConnectionState::idle;
        return true;
    }
    bool reserve(ConnectionAdmission gate,std::uint64_t now) {
        if(state_!=ConnectionState::idle || !gate.allowed()) return false;
        if(generation_==std::numeric_limits<std::uint64_t>::max()) {
            state_=ConnectionState::locked; return false;
        }
        ++generation_;
        offline_confirmed_=false;
        startup_.emplace();
        state_=ConnectionState::starting;
        if(!startup_->begin({id_.data(),id_.size()},generation_,now))
            return cleanup();
        return true;
    }
    bool next(ConnectionAdmission gate,const management::DeviceStatus& status,
              std::uint64_t now,unsigned remaining_ids,PublicationTicket& ticket,Message& out) {
        ticket={}; out={};
        if(state_!=ConnectionState::starting && state_!=ConnectionState::online)
            return false;
        if(!gate.allowed() || remaining_ids>65535) return cleanup();
        if(state_==ConnectionState::online) {
            const bool issued=periodic_->next(status,now,remaining_ids,ticket,out);
            if(periodic_->rejected()) return cleanup();
            return issued;
        }
        if(remaining_ids<startup_->remaining_messages()+1 ||
           !startup_->next(status,now,ticket,out)) return cleanup();
        return true;
    }
    bool acknowledge(ConnectionAdmission gate,PublicationTicket ticket,
                     std::uint64_t now,bool confirmed) {
        if(state_!=ConnectionState::starting && state_!=ConnectionState::online)
            return false;
        if(!gate.allowed()) return cleanup();
        if(state_==ConnectionState::online) {
            if(!periodic_->acknowledge(ticket,now,confirmed)) return cleanup();
            if(periodic_->offline_confirmed()) {
                offline_confirmed_=true;
                cleanup();
            }
            return true;
        }
        if(!startup_->acknowledge(ticket,now,confirmed)) return cleanup();
        if(startup_->state()==StartupState::complete) {
            periodic_.emplace();
            if(!periodic_->begin({id_.data(),id_.size()},generation_,now))
                return cleanup();
            startup_.reset();
            state_=ConnectionState::online;
        }
        return true;
    }
    bool poll(ConnectionAdmission gate,std::uint64_t now) {
        if(state_!=ConnectionState::starting && state_!=ConnectionState::online)
            return false;
        if(!gate.allowed()) return cleanup();
        if(state_==ConnectionState::starting && !startup_->poll(now))
            return cleanup();
        if(state_==ConnectionState::online && !periodic_->poll(now))
            return cleanup();
        return true;
    }
    void disconnected() {
        if(state_==ConnectionState::starting || state_==ConnectionState::online)
            cleanup();
    }
    // Must mean the actual transport is retired and its retained online
    // state addressed (or proven never issued), not simply a socket close.
    bool retired(bool confirmed) {
        if(state_!=ConnectionState::cleanup) return false;
        startup_.reset();
        periodic_.reset();
        state_=confirmed?ConnectionState::idle:ConnectionState::locked;
        return confirmed;
    }
    ConnectionState state() const { return state_; }
    std::uint64_t generation() const { return generation_; }
    bool offline_confirmed() const { return offline_confirmed_; }
private:
    bool cleanup() {
        if(startup_) startup_->cancel();
        if(periodic_) periodic_->cancel();
        state_=ConnectionState::cleanup;
        return false;
    }
    std::array<char,16> id_{};
    std::optional<StartupTransaction> startup_{};
    std::optional<PeriodicPublication> periodic_{};
    std::uint64_t generation_=0;
    ConnectionState state_=ConnectionState::unconfigured;
    bool offline_confirmed_=false;
};
}
