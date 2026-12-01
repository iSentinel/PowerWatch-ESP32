#pragma once
#include "ha_startup.hpp"

namespace powerwatch::ha {
// One connection owner. One frozen three-phase batch at a time.
// Ordinals continue after the startup transaction; no network operations.
class PeriodicPublication {
public:
    static constexpr std::uint64_t interval_ms=5000;
    PeriodicPublication()=default;
    PeriodicPublication(const PeriodicPublication&)=delete;
    PeriodicPublication& operator=(const PeriodicPublication&)=delete;
    bool begin(std::string_view id,std::uint64_t generation,std::uint64_t now);
    bool next(const management::DeviceStatus& status,std::uint64_t now,unsigned remaining_ids,
              PublicationTicket& ticket,Message& out);
    bool acknowledge(PublicationTicket ticket,std::uint64_t now,bool confirmed);
    bool poll(std::uint64_t now);
    bool rejected() const { return rejected_; }
    bool offline_confirmed() const { return offline_confirmed_; }
    void cancel() { rejected_=true; }
private:
    bool reject() { cancel(); return false; }
    static bool fresh(const management::DeviceStatus& status,std::uint64_t now);
    std::array<char,16> id_{};
    management::DeviceStatus sample_{};
    std::uint64_t generation_=0,last_=0,finished_=0;
    unsigned ordinal_=startup_items,phase_=0;
    std::uint64_t offline_sent_=0;
    bool active_=false,pending_=false,rejected_=false;
    bool offline_pending_=false,offline_confirmed_=false;
};
}
