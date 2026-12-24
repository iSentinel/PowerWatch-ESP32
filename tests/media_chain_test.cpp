#include "media_chain.hpp"
#include <cassert>
#include <cstdio>
using namespace powerwatch;
using namespace powerwatch::graphics;
namespace {
constexpr IPv4 ip{192,168,1,10};
struct Store {
    DeliveryRecord bytes{};
    unsigned writes=0;
    bool fail=false;
    explicit Store(DeliveryKind kind=DeliveryKind::photo) {
        DeliveryState s{};
        s.initialized=true; s.bot_id=1; s.chat_id=-123; s.boot_id=1; s.kind=kind;
        assert(encode_delivery(s,bytes));
    }
    bool read(DeliveryRecord& out) { out=bytes; return true; }
    bool write(const DeliveryRecord& in) {
        ++writes; if(fail) return false;
        bytes=in; return true;
    }
    DeliveryState state() const {
        DeliveryState s{};
        assert(decode_delivery(bytes,s)); return s;
    }
};
bool sink(void* ctx,const std::uint8_t*,std::size_t n) {
    *static_cast<std::size_t*>(ctx)+=n; return true;
}
struct Driver {
    Store& store;
    unsigned calls=0;
    std::uint64_t now=10000;
    bool complete=true,fail_ack=false;
    int status=200;
    std::string_view body=R"({"ok":true,"result":{"message_id":10,"chat":{"id":-123},"photo":[{"file_id":"fixture","file_unique_id":"unique","width":720,"height":480}]}})";
    BotResponseView post(const MediaRequest& r,const VoltageReport& report) {
        ++calls;
        const auto s=store.state();
        assert(s.pending!=MessageIntent::none && r.bound==store.bytes);
        assert(r.method==(s.pending==MessageIntent::create?"sendPhoto":"editMessageMedia"));
        std::size_t size=0;
        assert(stream_media_request(r,store.bytes,report,sink,&size) && size==r.size);
        if(fail_ack) store.fail=true;
        return {body,status,complete};
    }
    std::uint64_t now_ms() const { return now; }
};
BoundMeasurement sample(std::uint64_t now,std::uint64_t seq=1,
                        MainsState state=MainsState::present,
                        MainsState previous=MainsState::unknown) {
    const float v=state==MainsState::present?230.0F:0.0F;
    BoundMeasurement s{ip,{}};
    s.snapshot.observation={{{{v,true},{v,true},{v,true}}},now,true};
    s.snapshot.state=state; s.snapshot.published_ms=now;
    s.snapshot.last_event={{seq==1?SupplyChange::baseline:SupplyChange::transition,
                            previous,state,now,false},seq};
    return s;
}
struct Fixture {
    VoltageSample samples[2]{{2200,2200,2200},{2300,2300,2300}};
    std::uint32_t times[2]{0,5};
    BoundReport report(std::uint64_t now,std::uint64_t seq=1) {
        return {ip,1,seq,now,{samples,2,times,10}};
    }
};
void normal() {
    Store store; Driver d{store}; MediaChain<Store> chain(store); Fixture f;
    assert(chain.configure(ip,1,-123,1,true,0));
    auto r=f.report(d.now);
    assert(chain.step(d,sample(d.now),r,d.now,false)==ChainResult::idle);
    for(unsigned fault=0;fault<6;++fault) {
        auto bad=r;
        if(fault==0) ++bad.latest_ms;
        if(fault==1) ++bad.boot;
        if(fault==2) ++bad.event;
        if(fault==3) bad.meter[3]=11;
        if(fault==4) bad.report.elapsed_s=nullptr;
        if(fault==5) f.samples[1][0]=2310;
        assert(chain.step(d,sample(d.now),bad,d.now,true)==ChainResult::idle);
    }
    f.samples[1][0]=2300;
    assert(!store.writes && !d.calls);
    assert(chain.step(d,sample(d.now),r,d.now,true)==ChainResult::delivered);
    assert(store.writes==2 && d.calls==1);
    d.now=70000;
    assert(chain.step(d,sample(d.now),f.report(d.now),d.now,true)==ChainResult::idle);
    f.samples[0][0]=2250;
    assert(chain.step(d,sample(d.now),f.report(d.now),d.now,true)==ChainResult::delivered);
    assert(d.calls==2);
    assert(chain.step(d,sample(70001,2,MainsState::absent,MainsState::present),{},70001,true)
           ==ChainResult::idle);
    d.now=130000;
    d.body=R"({"ok":true,"result":{"message_id":11,"chat":{"id":-123},"photo":[{"file_id":"fixture","file_unique_id":"unique","width":720,"height":480}]}})";
    assert(chain.step(d,sample(d.now,3,MainsState::present,MainsState::absent),
                      f.report(d.now,3),d.now,true)==ChainResult::delivered);
    assert(d.calls==3 && store.state().message_id==11);
}
void faults() {
    Fixture f;
    for(unsigned fault=0;fault<4;++fault) {
        Store store; Driver d{store}; MediaChain<Store> chain(store);
        assert(chain.configure(ip,1,-123,1,true,0));
        store.fail=fault==0; d.complete=fault!=1; d.fail_ack=fault==2;
        if(fault==3) d.body=R"({"ok":true,"result":{"message_id":10,"chat":{"id":-123}}})";
        // NVS failures lock. No reply, or a reply that is not a photo,
        // leaves the new post unclear: it waits for the admin.
        const bool nvs=fault==0 || fault==2;
        const auto expected=nvs?ChainResult::locked:ChainResult::waiting;
        assert(chain.step(d,sample(d.now),f.report(d.now),d.now,true)==expected);
        assert(d.calls==(fault?1:0));
        if(fault==2) assert(store.state().pending==MessageIntent::create);
        if(!nvs) {
            assert(store.state().pending==MessageIntent::create);
            assert(chain.step(d,sample(d.now),f.report(d.now),d.now,true)==ChainResult::waiting);
            CreateCode code{};
            assert(create_code(store.state(),code));
            assert(chain.resolve_create(false,code.data(),d.now) && d.calls==1);
        }
        if(!nvs) assert(store.state().pending==MessageIntent::none);
        const auto again=nvs?ChainResult::locked:ChainResult::idle;
        assert(chain.step(d,sample(d.now),f.report(d.now),d.now,true)==again);
    }
}
void rate_limit() {
    Store store; Driver d{store}; MediaChain<Store> chain(store); Fixture f;
    assert(chain.configure(ip,1,-123,1,true,0));
    d.status=429;
    d.body=R"({"ok":false,"error_code":429,"description":"fixture","parameters":{"retry_after":120}})";
    assert(chain.step(d,sample(d.now),f.report(d.now),d.now,true)==ChainResult::cooldown);
    assert(store.state().cooldown_seconds==120 && store.state().pending==MessageIntent::none);
    d.now=129999;
    assert(chain.step(d,sample(d.now),f.report(d.now),d.now,true)==ChainResult::idle);
    assert(d.calls==1);
}
}
int main() {
    Store text(DeliveryKind::text); MediaChain<Store> denied(text);
    assert(!denied.configure(ip,1,-123,1,true,0) && !text.writes);
    normal(); faults(); rate_limit();
    std::puts("Media chain: PASS (fresh scope, snapshot, create/edit/rotation, dedup, 429, failures)");
}
