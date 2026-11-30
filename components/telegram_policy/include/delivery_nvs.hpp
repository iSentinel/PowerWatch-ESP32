#pragma once
#include "delivery_record.hpp"

namespace powerwatch {
// Requires initialized NVS and a single exclusive owner. No auto-create,
// erase, migration or retry on uncertain writes.
class DeliveryNvs {
public:
    explicit DeliveryNvs(bool admitted) : admitted_(admitted) {}
    DeliveryNvs(const DeliveryNvs&) = delete;
    DeliveryNvs& operator=(const DeliveryNvs&) = delete;
    bool read(DeliveryRecord& out);
    bool write(const DeliveryRecord& record);
private:
    bool admitted_=false, loaded_=false, locked_=false;
    DeliveryRecord last_{};
};
}
