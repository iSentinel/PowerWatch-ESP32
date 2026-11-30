#include "delivery_nvs.hpp"
#include "nvs.h"

namespace powerwatch {
namespace {
constexpr char ns[]="pw_telegram";
constexpr char key[]="delivery_v1";

bool read_blob(nvs_handle_t handle, DeliveryRecord& out) {
    out.fill(0);
    std::size_t size=out.size();
    DeliveryState decoded{};
    return nvs_get_blob(handle,key,out.data(),&size)==ESP_OK &&
           size==out.size() && decode_delivery(out,decoded);
}
}

bool DeliveryNvs::read(DeliveryRecord& out) {
    out.fill(0);
    if (!admitted_ || locked_) return false;
    nvs_handle_t handle{};
    if (nvs_open(ns,NVS_READONLY,&handle)!=ESP_OK) {
        locked_=true;
        return false;
    }
    const bool ok=read_blob(handle,out);
    nvs_close(handle);
    if (!ok) { locked_=true; out.fill(0); return false; }
    last_=out;
    loaded_=true;
    return true;
}

bool DeliveryNvs::write(const DeliveryRecord& record) {
    DeliveryState decoded{};
    if (!admitted_ || !loaded_ || locked_ || !decode_delivery(record,decoded))
        return false;
    nvs_handle_t handle{};
    if (nvs_open(ns,NVS_READWRITE,&handle)!=ESP_OK) {
        locked_=true;
        return false;
    }
    DeliveryRecord previous{};
    // Not a multi-writer CAS. Compare under the exclusive-owner contract.
    const bool ok=read_blob(handle,previous) && previous==last_ &&
        nvs_set_blob(handle,key,record.data(),record.size())==ESP_OK &&
        nvs_commit(handle)==ESP_OK;
    nvs_close(handle);
    if (!ok) { locked_=true; return false; }
    loaded_=false; // Require an explicit readback before another write.
    return true;
}
}
