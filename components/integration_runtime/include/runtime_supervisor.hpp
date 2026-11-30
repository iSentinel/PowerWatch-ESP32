#pragma once
#include "transport_mailbox.hpp"

namespace powerwatch {

// Driver contract: submit(false) owns no resources, poll acknowledges cleanup.
// One supervisor caller; driver owns the transport in a separate worker.
class RuntimeSupervisor {
public:
    bool configure(Service service, bool enabled, std::uint64_t interval,
                   std::uint64_t now) {
        if (locked_ || service == Service::svitlobot) return false;
        return controller_.configure(service, enabled, interval, now);
    }

    template<class Driver>
    void step(Driver& driver, const DispatchSettings& settings,
              std::uint64_t now, bool network, bool time_valid) {
        if (locked_) return;
        const auto command = controller_.tick(settings, now, network, time_valid);
        const auto token = command.request.token;
        if (command.request.action == RequestAction::cancel) {
            driver.cancel(token);
        } else if (command.request.action == RequestAction::start) {
            if (active_ != 0) {
                locked_ = true;
                return;
            }
            if (driver.submit(command, network, time_valid)) active_ = token;
            else if (!controller_.finish(token, {false, true}, now)) locked_ = true;
        }
        Completion result{};
        if (driver.poll(result)) {
            if (active_ == 0 || result.token != active_ ||
                !controller_.finish(result.token, result.report, now)) {
                locked_ = true;
                return;
            }
            active_ = 0;
        }
    }

    bool locked() const { return locked_ || controller_.locked(); }
    bool busy() const { return active_ != 0; }

private:
    DispatchController controller_{};
    std::uint64_t active_ = 0;
    bool locked_ = false;
};
}
