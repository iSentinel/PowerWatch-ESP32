#pragma once
#include "boot_rebind.hpp"

namespace powerwatch {
// Requires initialized NVS and a single exclusive owner. No auto-create,
// erase, migration or retry on uncertain writes.
enum class InitCommit { denied, exists, committed, uncertain };
enum class RebindCommit { denied, manual_reconciliation, committed, uncertain };

class DeliveryNvs {
public:
    explicit DeliveryNvs(bool admitted) : admitted_(admitted) {}
    ~DeliveryNvs();
    DeliveryNvs(const DeliveryNvs&) = delete;
    DeliveryNvs& operator=(const DeliveryNvs&) = delete;
    // Fresh-device maintenance only; no overwrite or automatic reset.
    InitCommit initialize(std::uint64_t boot,std::int64_t chat,std::uint64_t bot,
                          bool approved,bool fresh_device);
    bool read(DeliveryRecord& out);
    bool write(const DeliveryRecord& record);
    // Exclusive maintenance operation before constructing a delivery owner.
    // Approval must bind the reviewed bytes and requested new scope.
    RebindCommit rebind(const DeliveryRecord& reviewed,std::uint64_t boot,
                        std::int64_t chat,std::uint64_t bot,bool approved);
private:
    bool acquire();
    bool owns_=false;
    bool admitted_=false, loaded_=false, locked_=false;
    bool maintenance_used_=false;
    DeliveryRecord last_{};
};
}
