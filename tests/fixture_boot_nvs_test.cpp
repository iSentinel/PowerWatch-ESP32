#include "fixture_boot_nvs.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <thread>
using namespace powerwatch::management;
namespace {
FixtureBootBytes disk{},staged{};
FixtureBootRecord record{};
unsigned opens=0,closes=0,reads=0,writes=0,commits=0,fault=0;
bool opened=false;
nvs_open_mode_t mode=NVS_READONLY;
void reset() {
    assert(!opened);
    opens=closes=reads=writes=commits=fault=0;
    record={};
    record.trust.board[0]=1; record.trust.owner_key[0]=2;
    record.trust.generation=3; record.sequence=1; record.entropy[0]=9;
    assert(encode_fixture_boot(record,disk));
}
FixtureBootBytes next_record() {
    auto next=record;
    ++next.sequence; next.entropy[0]=8;
    FixtureBootBytes bytes{};
    assert(encode_fixture_boot(next,bytes));
    return bytes;
}
}
esp_err_t nvs_open(const char* name,nvs_open_mode_t m,nvs_handle_t* h) {
    assert(!opened && std::strcmp(name,"pw_tls_qa")==0);
    ++opens;
    if ((opens==1 && fault==1) || (opens==2 && fault==4) ||
        (opens==3 && fault==9)) return ESP_FAIL;
    opened=true; mode=m; *h=1;
    return ESP_OK;
}
esp_err_t nvs_get_blob(nvs_handle_t h,const char* key,void* out,std::size_t* size) {
    assert(opened && h==1 && std::strcmp(key,"boot_v1")==0);
    assert(out && *size==disk.size());
    ++reads;
    if (reads==1 && fault==2) return ESP_ERR_NVS_NOT_FOUND;
    if (reads==1 && fault==3) { *size=1; return ESP_OK; }
    auto copy=disk;
    if (reads==2 && fault==5) copy=next_record();
    if (reads==2 && fault==6) return ESP_FAIL;
    if (reads==3 && fault==10) copy[0]^=1;
    if (reads==3 && fault==11) copy.fill(0);
    std::memcpy(out,copy.data(),copy.size());
    return ESP_OK;
}
esp_err_t nvs_set_blob(nvs_handle_t h,const char* key,const void* in,std::size_t size) {
    assert(opened && mode==NVS_READWRITE && h==1 && std::strcmp(key,"boot_v1")==0);
    assert(size==staged.size());
    ++writes;
    std::memcpy(staged.data(),in,size);
    return fault==7?ESP_FAIL:ESP_OK;
}
esp_err_t nvs_commit(nvs_handle_t h) {
    assert(opened && mode==NVS_READWRITE && h==1);
    ++commits;
    disk=staged;
    return fault==8?ESP_FAIL:ESP_OK;
}
void nvs_close(nvs_handle_t h) { assert(opened && h==1); opened=false; ++closes; }

namespace {
void success() {
    reset();
    FixtureBootBytes bytes{};
    const auto next=next_record();
    FixtureBootNvs disabled(false);
    assert(!disabled.read(bytes) && opens==0);
    {
        FixtureBootNvs store(true);
        assert(store.read(bytes) && bytes==disk);
        std::thread rival([] {
            FixtureBootNvs contender(true);
            FixtureBootBytes value{};
            assert(!contender.read(value));
        });
        rival.join();
        assert(opens==1);
        assert(store.write(next) && opened && writes==1 && commits==0);
        assert(store.commit() && !opened && commits==1);
        assert(store.read(bytes) && bytes==next);
        assert(!store.read(bytes) && bytes==FixtureBootBytes{});
        assert(!store.write(next) && !store.commit());
        assert(opens==3 && closes==3);
    }
    FixtureBootNvs reader(true);
    assert(reader.read(bytes) && bytes==next);
}
void faults() {
    for (unsigned i=1;i<=11;++i) {
        reset(); fault=i;
        FixtureBootNvs store(true);
        FixtureBootBytes bytes{};
        const auto next=next_record();
        assert(!(store.read(bytes) && store.write(next) && store.commit() && store.read(bytes)));
        assert(!opened && writes<2 && commits<2);
        const auto n=opens;
        assert(!store.read(bytes) && bytes==FixtureBootBytes{});
        assert(!store.write(next) && !store.commit() && opens==n);
        assert(closes==opens-((i==1 || i==4 || i==9)?1U:0U));
        if (i<=6) assert(writes==0 && commits==0);
        if (i==7) assert(writes==1 && commits==0);
        if (i>=8) assert(writes==1 && commits==1);
    }
}
void invalid_transition() {
    for (unsigned i=0;i<4;++i) {
        reset();
        FixtureBootNvs store(true);
        FixtureBootBytes bytes{};
        assert(store.read(bytes));
        auto changed=record;
        if (i==0) changed.sequence+=2;
        if (i==1) ++changed.trust.generation;
        if (i==2) ++changed.sequence;
        if (i==3) { ++changed.sequence; changed.entropy[0]=8; ++changed.trust.board[0]; }
        if (i<2) changed.entropy[0]=8;
        assert(encode_fixture_boot(changed,bytes));
        assert(!store.write(bytes) && !writes && opens==1);
    }
}
struct Evidence {
    FixtureStoreCheck value{};
    unsigned reads=0,revocation=0;
    Evidence() {
        value={{record.trust,record.trust.board,true,true,true},true,true};
    }
    static FixtureStoreCheck check(void* context) {
        auto& self=*static_cast<Evidence*>(context);
        auto result=self.value;
        if (++self.reads==self.revocation) result.exclusive=false;
        return result;
    }
};
constexpr std::array<unsigned char,8> fresh{8,0,0,0,0,0,0,0};
void transaction_success() {
    reset();
    const auto next=next_record();
    FixtureTlsTrust trust(record.trust);
    Evidence evidence;
    FixtureBootEpoch::BootId boot{};
    {
        FixtureBootNvs store(true);
        FixtureBootTransaction tx(record,trust,store,Evidence::check,&evidence);
        assert(tx.advance(fresh,true,boot)==FixtureStoreResult::confirmed);
        assert(boot[7]==2 && boot[8]==8 && disk==next);
        assert(opens==3 && closes==3 && writes==1 && commits==1);
        assert(!opened);
    }
    // Even a new adapter must reject the previously reviewed watermark.
    FixtureTlsTrust other(record.trust);
    FixtureBootNvs store(true);
    FixtureBootTransaction stale(record,other,store,Evidence::check,&evidence);
    assert(stale.advance(fresh,true,boot)==FixtureStoreResult::denied);
    assert(boot==FixtureBootEpoch::BootId{} && writes==1 && !opened);
}
void transaction_faults() {
    for (unsigned i=1;i<=11;++i) {
        reset(); fault=i;
        FixtureTlsTrust trust(record.trust);
        FixtureBootNvs store(true);
        Evidence evidence;
        FixtureBootTransaction tx(record,trust,store,Evidence::check,&evidence);
        FixtureBootEpoch::BootId boot{};
        boot[0]=1;
        const auto expected=i<=3?FixtureStoreResult::denied:FixtureStoreResult::uncertain;
        assert(tx.advance(fresh,true,boot)==expected);
        assert(boot==FixtureBootEpoch::BootId{} && !opened);
        const auto before=writes;
        assert(tx.advance(fresh,true,boot)==FixtureStoreResult::denied);
        assert(writes==before && !store.commit() && !opened);
        assert(!trust.check(evidence.value.identity));
    }
}
void transaction_revocation() {
    for (unsigned i=1;i<=6;++i) {
        reset();
        FixtureTlsTrust trust(record.trust);
        FixtureBootNvs store(true);
        Evidence evidence;
        evidence.revocation=i;
        FixtureBootTransaction tx(record,trust,store,Evidence::check,&evidence);
        FixtureBootEpoch::BootId boot{};
        const auto expected=i<=3?FixtureStoreResult::denied:FixtureStoreResult::uncertain;
        assert(tx.advance(fresh,true,boot)==expected);
        // Revocation immediately after set must release the staged handle.
        assert(!opened && closes==opens && boot==FixtureBootEpoch::BootId{});
        assert(writes==(i<=3?0U:1U) && commits==(i<=4?0U:1U));
        assert(!store.commit() && !trust.check(evidence.value.identity));
    }
}
void abandoned_write() {
    reset();
    FixtureBootBytes bytes{};
    {
        FixtureBootNvs store(true);
        assert(store.read(bytes) && store.write(next_record()));
        assert(opened && !commits);
    }
    assert(!opened && !commits && closes==opens);
}
}
int main() {
    success(); faults(); invalid_transition(); abandoned_write();
    transaction_success(); transaction_faults(); transaction_revocation();
    std::puts("TLS boot NVS transaction integration: PASS (17 faults, immediate abort, stale floor)");
    std::puts("TLS boot NVS adapter: PASS (11 SDK faults, 4 invalid transitions, exclusive, no implicit commit)");
}
