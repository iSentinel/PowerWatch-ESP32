#pragma once
#include "geek_storage.hpp"
#include "sd_history_lifecycle.hpp"
#include "sdmmc_cmd.h"

namespace powerwatch::geek {
// Exclusive synchronous board-level owner. No automatic mount or destructor I/O.
// Caller must retain the owner and close every descriptor before end().
class SdHistoryMount {
public:
    SdHistoryMount() : lifecycle_(driver_) {}
    SdHistoryMount(const SdHistoryMount&)=delete;
    SdHistoryMount& operator=(const SdHistoryMount&)=delete;
    bool begin(bool opt_in,const SdProbe& probe);
    bool end(bool all_files_closed);
    SdHistoryState state() const { return lifecycle_.state(); }
    static constexpr const char* path="/pwhist";
private:
    struct Driver {
        sdmmc_card_t* card=nullptr;
        bool mount_existing();
        bool unmount();
    };
    Driver driver_{};
    SdHistoryLifecycle<Driver> lifecycle_;
};
}
