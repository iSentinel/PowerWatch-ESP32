#include "delivery_nvs.hpp"
#include "nvs.h"
#include <atomic>

namespace powerwatch {
namespace {
std::atomic_bool occupied{false};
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

DeliveryNvs::~DeliveryNvs() {
    if (owns_) occupied.store(false);
}

bool DeliveryNvs::acquire() {
    if (!admitted_ || locked_) return false;
    if (owns_) return true;
    bool expected=false;
    owns_=occupied.compare_exchange_strong(expected,true);
    if (!owns_) locked_=true;
    return owns_;
}

bool DeliveryNvs::read(DeliveryRecord& out) {
    out.fill(0);
    if (!acquire()) return false;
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
    if (!admitted_ || !owns_ || !loaded_ || locked_ || !decode_delivery(record,decoded))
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
    maintenance_used_=true;
    loaded_=false; // Require an explicit readback before another write.
    return true;
}
InitCommit DeliveryNvs::initialize(std::uint64_t boot,std::int64_t chat,
                                   std::uint64_t bot,bool approved,bool fresh_device) {
    constexpr auto limit=static_cast<std::int64_t>(bot_id_max);
    if (!admitted_ || locked_ || loaded_ || maintenance_used_ || !approved ||
        !fresh_device || !boot || !chat || chat < -limit || chat>limit ||
        !bot || bot>bot_id_max) return InitCommit::denied;
    if (!acquire()) return InitCommit::denied;
    maintenance_used_=true;
    locked_=true;
    // A preexisting namespace is required. Do not create one implicitly.
    nvs_handle_t h{};
    if (nvs_open(ns,NVS_READONLY,&h)!=ESP_OK) return InitCommit::denied;
    std::size_t size=0;
    const auto probe=nvs_get_blob(h,key,nullptr,&size);
    nvs_close(h);
    if (probe==ESP_OK) return InitCommit::exists;
    if (probe!=ESP_ERR_NVS_NOT_FOUND) return InitCommit::denied;
    DeliveryState state{};
    state.initialized=true; state.bot_id=bot; state.chat_id=chat; state.boot_id=boot;
    DeliveryRecord next{}, check{};
    if (!encode_delivery(state,next)) return InitCommit::denied;
    if (nvs_open(ns,NVS_READWRITE,&h)!=ESP_OK) return InitCommit::uncertain;
    size=0;
    const auto again=nvs_get_blob(h,key,nullptr,&size);
    if (again!=ESP_ERR_NVS_NOT_FOUND) {
        nvs_close(h);
        return again==ESP_OK?InitCommit::exists:InitCommit::uncertain;
    }
    const bool ok=nvs_set_blob(h,key,next.data(),next.size())==ESP_OK &&
        nvs_commit(h)==ESP_OK && read_blob(h,check) && check==next;
    nvs_close(h);
    return ok?InitCommit::committed:InitCommit::uncertain;
}

RebindCommit DeliveryNvs::rebind(const DeliveryRecord& reviewed,std::uint64_t boot,
                                 std::int64_t chat,std::uint64_t bot,bool approved) {
    if (!admitted_ || locked_ || loaded_ || maintenance_used_ || !approved)
        return RebindCommit::denied;
    if (!acquire()) return RebindCommit::denied;
    maintenance_used_=true;
    DeliveryRecord current{},check{};
    if (!read(current)) return RebindCommit::denied;
    const auto plan=plan_boot_rebind(current,reviewed,boot,chat,bot,true);
    if (plan.result!=BootRebindResult::ready) {
        locked_=true;
        return plan.result==BootRebindResult::manual_reconciliation ?
            RebindCommit::manual_reconciliation : RebindCommit::denied;
    }
    if (!write(plan.next) || !read(check) || check!=plan.next) {
        locked_=true;
        return RebindCommit::uncertain;
    }
    // Retire the maintenance instance, even after a successful readback.
    locked_=true;
    return RebindCommit::committed;
}

}
