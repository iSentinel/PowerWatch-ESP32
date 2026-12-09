#include "fixture_boot_nvs.hpp"
#include <atomic>
#include <limits>

namespace powerwatch::management {
namespace {
std::atomic_bool occupied{false};
constexpr char ns[]="pw_tls_qa";
constexpr char key[]="boot_v1";

bool read_exact(nvs_handle_t handle,FixtureBootBytes& out) {
    out={};
    std::size_t size=out.size();
    FixtureBootRecord record{};
    return nvs_get_blob(handle,key,out.data(),&size)==ESP_OK &&
        size==out.size() && decode_fixture_boot(out.data(),out.size(),record);
}
bool advances(const FixtureBootBytes& prior,const FixtureBootBytes& next) {
    FixtureBootRecord a{},b{};
    return decode_fixture_boot(prior.data(),prior.size(),a) &&
        decode_fixture_boot(next.data(),next.size(),b) && a.trust==b.trust &&
        a.sequence!=std::numeric_limits<std::uint64_t>::max() &&
        b.sequence==a.sequence+1 && a.entropy!=b.entropy;
}
}
FixtureBootNvs::~FixtureBootNvs() {
    release_handle();
    if (owns_) occupied.store(false);
}
void FixtureBootNvs::release_handle() {
    if (opened_) {
        nvs_close(handle_);
        opened_=false;
        handle_={};
    }
}
void FixtureBootNvs::abort() {
    state_=State::locked;
    release_handle();
}
bool FixtureBootNvs::fail() {
    abort();
    return false;
}
bool FixtureBootNvs::acquire() {
    if (!admitted_ || state_==State::locked) return false;
    if (owns_) return true;
    bool expected=false;
    owns_=occupied.compare_exchange_strong(expected,true);
    return owns_;
}
bool FixtureBootNvs::read(FixtureBootBytes& out) {
    out={};
    if ((state_!=State::fresh && state_!=State::committed) || !acquire())
        return fail();
    nvs_handle_t handle{};
    if (nvs_open(ns,NVS_READONLY,&handle)!=ESP_OK) return fail();
    const bool ok=read_exact(handle,out);
    nvs_close(handle);
    if (!ok || (state_==State::committed && out!=next_)) {
        out={};
        return fail();
    }
    if (state_==State::fresh) {
        previous_=out;
        state_=State::loaded;
    } else {
        state_=State::finished;
    }
    return true;
}
bool FixtureBootNvs::write(const FixtureBootBytes& next) {
    if (state_!=State::loaded || !owns_ || !advances(previous_,next))
        return fail();
    // The previous readonly open and exact read must have succeeded.
    if (nvs_open(ns,NVS_READWRITE,&handle_)!=ESP_OK) return fail();
    opened_=true;
    FixtureBootBytes current{};
    if (!read_exact(handle_,current) || current!=previous_) return fail();
    if (nvs_set_blob(handle_,key,next.data(),next.size())!=ESP_OK) return fail();
    next_=next;
    state_=State::staged;
    return true;
}
bool FixtureBootNvs::commit() {
    if (state_!=State::staged || !opened_) return fail();
    const bool ok=nvs_commit(handle_)==ESP_OK;
    release_handle();
    if (!ok) return fail();
    state_=State::committed;
    return true;
}
}
