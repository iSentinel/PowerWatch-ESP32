#pragma once
#include "ha_voltage.hpp"

namespace powerwatch::ha {
struct PublicationTicket {
    std::uint64_t connection=0;
    unsigned ordinal=0;
};
enum class StartupState { fresh, ready, pending, complete, rejected };

// Boot-local, single-owner ordered transaction. No MQTT driver.
// Connection generations must be unique and independently bound to the
// actual broker acknowledgements by the caller.
class StartupTransaction {
public:
    static constexpr std::uint64_t total_budget_ms=20000;
    static constexpr std::uint64_t ack_budget_ms=3000;
    StartupTransaction()=default;
    StartupTransaction(const StartupTransaction&)=delete;
    StartupTransaction& operator=(const StartupTransaction&)=delete;
    bool begin(std::string_view id,std::uint64_t connection,std::uint64_t now);
    bool next(const management::DeviceStatus& status,std::uint64_t now,
              PublicationTicket& ticket,Message& out);
    bool acknowledge(PublicationTicket ticket,std::uint64_t now,bool confirmed);
    bool poll(std::uint64_t now);
    void cancel() { state_=StartupState::rejected; }
    StartupState state() const { return state_; }
    unsigned remaining_messages() const { return startup_items-index_; }
private:
    bool time_ok(std::uint64_t now);
    bool sample_fresh(std::uint64_t now) const;
    bool reject();
    std::array<char,16> id_{};
    management::DeviceStatus sample_{};
    std::uint64_t connection_=0,start_=0,last_=0,sent_=0;
    unsigned index_=0;
    StartupState state_=StartupState::fresh;
};
}
