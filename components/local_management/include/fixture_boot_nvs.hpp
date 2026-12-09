#pragma once
#include "fixture_boot_store.hpp"
#include "nvs.h"

namespace powerwatch::management {
// One transaction, pre-provisioned namespace and record only.
// Caller initializes NVS and establishes external exclusive authority.
class FixtureBootNvs final:public FixtureBootStore {
public:
    explicit FixtureBootNvs(bool admitted):admitted_(admitted) {}
    ~FixtureBootNvs() override;
    FixtureBootNvs(const FixtureBootNvs&)=delete;
    FixtureBootNvs& operator=(const FixtureBootNvs&)=delete;
    bool read(FixtureBootBytes& out) override;
    bool write(const FixtureBootBytes& next) override;
    bool commit() override;
    void abort() override;
private:
    enum class State { fresh,loaded,staged,committed,finished,locked };
    bool acquire();
    bool fail();
    void release_handle();
    bool admitted_=false,owns_=false,opened_=false;
    State state_=State::fresh;
    nvs_handle_t handle_{};
    FixtureBootBytes previous_{},next_{};
};
}
