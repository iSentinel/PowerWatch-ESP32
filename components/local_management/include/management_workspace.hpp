#pragma once
#include "read_connection.hpp"
#include <atomic>
#include <optional>

namespace powerwatch::management {
// Reserve before accepting/handshaking a connection. Single lease, no heap.
// Destruction without confirmed close permanently locks the slot.
class ConnectionSlot {
public:
    enum class State { idle, busy, locked };
    class Lease {
    public:
        explicit Lease(ConnectionSlot& slot):slot_(slot) {
            auto expected=State::idle;
            acquired_=slot_.state_.compare_exchange_strong(expected,State::busy);
            if(acquired_) slot_.storage_.emplace();
        }
        Lease(const Lease&)=delete;
        Lease& operator=(const Lease&)=delete;
        ~Lease() {
            if(!acquired_) return;
            slot_.storage_.reset();
            slot_.state_.store(closed_?State::idle:State::locked);
        }
        explicit operator bool() const { return acquired_; }
        template<class Driver>
        bool serve(Driver& driver,std::string_view authority,StatusSnapshot& snapshots) {
            if(!acquired_ || used_) return false;
            used_=true;
            ReadSession session;
            session.begin(driver.current(),driver.now_ms());
            auto& storage=*slot_.storage_;
            const auto result=read_connection_result(session,driver,authority,snapshots,
                storage.request,storage.response);
            closed_=result.closed;
            return result.exchanged && result.closed;
        }
        // For a failed/aborted accept or handshake, only after actual
        // transport cleanup (or proof no transport was opened).
        bool retire(bool confirmed_closed) {
            if(!acquired_ || used_) return false;
            used_=true; closed_=confirmed_closed;
            return closed_;
        }
    private:
        ConnectionSlot& slot_;
        bool acquired_=false,used_=false,closed_=false;
    };
    State state() const { return state_.load(); }
private:
    struct Storage {
        RequestFrame request;
        ReadResponse response;
    };
    std::atomic<State> state_{State::idle};
    std::optional<Storage> storage_{};
};
// Snapshot lifetime is independent of each one-shot connection.
struct ManagementWorkspace {
    ConnectionSlot connection;
    StatusSnapshot snapshots;
};
constexpr std::size_t management_workspace_limit=10240;
static_assert(sizeof(ManagementWorkspace)<=management_workspace_limit,
              "Local management workspace exceeds static budget");
}
