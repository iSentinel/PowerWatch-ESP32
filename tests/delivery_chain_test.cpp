#include "delivery_chain.hpp"
#include <cassert>
#include <cstdio>

using namespace powerwatch;
namespace {
constexpr IPv4 ip{192,168,1,10};
struct Store {
    DeliveryRecord data{};
    unsigned writes=0;
    bool fail=false;
    Store() {
        DeliveryState s{};
        s.initialized=true; s.bot_id=1; s.chat_id=-123; s.boot_id=1;
        assert(encode_delivery(s,data));
    }
    bool read(DeliveryRecord& out) { out=data; return true; }
    bool write(const DeliveryRecord& in) {
        ++writes;
        if (fail) return false;
        data=in; return true;
    }
    DeliveryState state() const {
        DeliveryState s{};
        assert(decode_delivery(data,s));
        return s;
    }
};
struct Driver {
    Store& store;
    unsigned calls=0;
    std::uint64_t now=0;
    std::string_view expected_text{};
    bool complete=true, fail_ack=false;
    int status=200;
    std::string_view body=R"({"ok":true,"result":{"message_id":10,"chat":{"id":-123}}})";
    BotResponseView post(const BotRequest& request) {
        ++calls;
        const auto s=store.state();
        assert(s.pending!=MessageIntent::none);
        assert(request.method==(s.pending==MessageIntent::create?"sendMessage":"editMessageText"));
        assert(request.size && request.json[request.size]==0);
        if (!expected_text.empty())
            assert(std::string_view(request.json.data(),request.size).find(
                expected_text)!=std::string_view::npos);
        if (fail_ack) store.fail=true;
        return {body,status,complete};
    }
    std::uint64_t now_ms() const { return now; }
};
BoundMeasurement sample(std::uint64_t now,std::uint64_t seq=1,
                        MainsState current=MainsState::present,
                        MainsState previous=MainsState::unknown) {
    const float volts=current==MainsState::present?230.0F:0.0F;
    BoundMeasurement m{ip,{}};
    m.snapshot.observation={{{{volts,true},{volts,true},{volts,true}}},now,true};
    m.snapshot.published_ms=now; m.snapshot.state=current;
    m.snapshot.last_event={{seq==1?SupplyChange::baseline:SupplyChange::transition,
                            previous,current,now,false},seq};
    return m;
}
void normal() {
    Store store; Driver driver{store}; DeliveryChain<Store> chain(store);
    assert(!chain.configure(ip,1,-123,1,false,0));
    assert(chain.configure(ip,1,-123,1,true,0));
    assert(chain.step(driver,sample(0),0,false)==ChainResult::idle);
    assert(chain.step(driver,sample(0),0,true)==ChainResult::delivered);
    assert(driver.calls==1 && store.writes==2 && store.state().message_id==10);
    driver.now=60000;
    assert(chain.step(driver,sample(60000),60000,true)==ChainResult::idle);
    auto changed=sample(60001); changed.snapshot.observation.phases[0].volts=231;
    driver.now=60001;
    assert(chain.step(driver,changed,60001,true)==ChainResult::delivered);
    assert(driver.calls==2);
    assert(chain.step(driver,sample(60002,2,MainsState::absent,MainsState::present),
                      60002,true)==ChainResult::idle); // Existing cooldown.
    assert(driver.calls==2 && store.state().acknowledged==1);
    driver.now=120001;
    auto absent=sample(120001,2,MainsState::absent,MainsState::present);
    absent.snapshot.last_event.event.observed_ms=60002;
    assert(chain.step(driver,absent,120001,true)==ChainResult::delivered);
    assert(driver.calls==3 && store.state().acknowledged==2 && store.state().message_id==10);
    driver.now=180001;
    driver.body=R"({"ok":true,"result":{"message_id":11,"chat":{"id":-123}}})";
    assert(chain.step(driver,sample(180001,3,MainsState::present,MainsState::absent),
                      180001,true)==ChainResult::delivered);
    assert(driver.calls==4 && store.state().message_id==11);
}
void short_outage() {
    Store store; Driver driver{store}; DeliveryChain<Store> chain(store);
    assert(chain.configure(ip,1,-123,1,true,0));
    assert(chain.step(driver,sample(0),0,true)==ChainResult::delivered);
    auto absent=sample(15000,2,MainsState::absent,MainsState::present);
    assert(chain.step(driver,absent,15000,true)==ChainResult::idle);
    assert(driver.calls==1 && store.state().acknowledged==1);
    auto restored=sample(30000,3,MainsState::present,MainsState::absent);
    assert(chain.step(driver,restored,30000,true)==ChainResult::idle);
    assert(driver.calls==1 && store.state().acknowledged==2);
    assert(store.state().message_id==10 && store.state().pending==MessageIntent::none);
    restored.snapshot.observation.observed_ms=60000;
    restored.snapshot.published_ms=60000;
    driver.now=60000;
    driver.body=R"({"ok":true,"result":{"message_id":11,"chat":{"id":-123}}})";
    assert(chain.step(driver,restored,60000,true)==ChainResult::delivered);
    assert(driver.calls==2 && store.state().message_id==11);
    assert(store.state().acknowledged==3 && store.state().pending==MessageIntent::none);
    assert(chain.step(driver,restored,60000,true)==ChainResult::idle);
}
void meter_notice() {
    Store store; Driver driver{store}; DeliveryChain<Store> chain(store);
    assert(chain.configure(ip,1,-123,1,true,0));
    const BoundMeasurement missing{ip,{}};
    const auto notice=MeterNotice::unreachable;
    assert(chain.step(driver,missing,0,true,notice)==ChainResult::idle);
    assert(driver.calls==0 && store.writes==0);
    assert(chain.step(driver,sample(0),0,true,notice)==ChainResult::delivered);
    assert(driver.calls==1 && store.state().acknowledged==1);
    assert(chain.step(driver,missing,59999,true,notice)==ChainResult::idle);
    assert(chain.step(driver,missing,60000,false,notice)==ChainResult::idle);
    driver.now=60000;
    driver.expected_text="Лічильник недоступний";
    assert(chain.step(driver,missing,60000,true,notice)==ChainResult::delivered);
    assert(driver.calls==2 && store.state().acknowledged==1 &&
           store.state().message_id==10 && store.state().pending==MessageIntent::none);
    assert(chain.step(driver,missing,120000,true,notice)==ChainResult::idle);
    assert(driver.calls==2);
    driver.now=120000;
    driver.expected_text="Ймовірно, світла немає";
    assert(chain.step(driver,missing,120000,true,MeterNotice::suspected_outage)
           ==ChainResult::delivered);
    assert(driver.calls==3 && store.state().acknowledged==1);
    // A truly unobserved power-event gap is not consumed by a notice.
    const auto restored=sample(180000,3,MainsState::present,MainsState::absent);
    assert(chain.step(driver,restored,180000,true)==ChainResult::locked);
    assert(driver.calls==3 && store.state().acknowledged==1);
}

void observed_gap_cycle() {
    Store store; Driver driver{store}; DeliveryChain<Store> chain(store);
    assert(chain.configure(ip,1,-123,1,true,0));
    assert(chain.step(driver,sample(0),0,true)==ChainResult::delivered);
    BoundMeasurement gap{ip,{}};
    gap.snapshot.published_ms=60000;
    gap.snapshot.last_event={{SupplyChange::unknown,MainsState::present,
                              MainsState::unknown,10000,true},2};
    driver.now=60000;
    driver.expected_text="Лічильник недоступний";
    assert(chain.step(driver,gap,60000,true,MeterNotice::unreachable)
           ==ChainResult::delivered);
    assert(driver.calls==2 && store.state().acknowledged==1);
    auto baseline=sample(80000,3,MainsState::present,MainsState::unknown);
    baseline.snapshot.last_event.event.change=SupplyChange::baseline;
    baseline.snapshot.last_event.event.continuity_lost=true;
    assert(chain.step(driver,baseline,80000,true)==ChainResult::idle);
    baseline.snapshot.observation.observed_ms=120000;
    baseline.snapshot.published_ms=120000;
    driver.now=120000;
    driver.expected_text="Є світло";
    driver.status=429;
    driver.body=R"({"ok":false,"error_code":429,"description":"fixture","parameters":{"retry_after":120}})";
    assert(chain.step(driver,baseline,120000,true)==ChainResult::cooldown);
    assert(driver.calls==3 && store.state().acknowledged==2 &&
           store.state().message_id==10 && store.state().pending==MessageIntent::none);
    baseline.snapshot.observation.observed_ms=239999;
    baseline.snapshot.published_ms=239999;
    assert(chain.step(driver,baseline,239999,true)==ChainResult::idle);
    assert(driver.calls==3);
    baseline.snapshot.observation.observed_ms=240000;
    baseline.snapshot.published_ms=240000;
    driver.now=240000;
    driver.status=200;
    driver.body=R"({"ok":true,"result":{"message_id":10,"chat":{"id":-123}}})";
    assert(chain.step(driver,baseline,240000,true)==ChainResult::delivered);
    assert(driver.calls==4 && store.state().acknowledged==3 &&
           store.state().message_id==10 && store.state().pending==MessageIntent::none);
    assert(chain.step(driver,baseline,240000,true)==ChainResult::idle);
    assert(driver.calls==4);
}

void faults() {
    for (unsigned fault=0;fault<3;++fault) {
        Store store; Driver driver{store}; DeliveryChain<Store> chain(store);
        assert(chain.configure(ip,1,-123,1,true,0));
        store.fail=fault==0; driver.complete=fault!=1; driver.fail_ack=fault==2;
        assert(chain.step(driver,sample(0),0,true)==ChainResult::locked);
        assert(driver.calls==(fault==0?0:1));
        assert(chain.step(driver,sample(60000),60000,true)==ChainResult::locked);
        if (fault) {
            assert(store.state().pending==MessageIntent::create);
            DeliveryChain<Store> recovery(store);
            assert(!recovery.configure(ip,1,-123,1,true,0));
        }
    }
}
void rate_limit() {
    Store store; Driver driver{store}; DeliveryChain<Store> chain(store);
    assert(chain.configure(ip,1,-123,1,true,0));
    driver.status=429;
    driver.body=R"({"ok":false,"error_code":429,"description":"fixture","parameters":{"retry_after":120}})";
    assert(chain.step(driver,sample(0),0,true)==ChainResult::cooldown);
    assert(store.state().cooldown_seconds==120 && store.state().pending==MessageIntent::none);
    assert(chain.step(driver,sample(119999),119999,true)==ChainResult::idle);
    assert(driver.calls==1);
    driver.now=120000;
    driver.status=200;
    driver.body=R"({"ok":true,"result":{"message_id":10,"chat":{"id":-123}}})";
    assert(chain.step(driver,sample(120000),120000,true)==ChainResult::delivered);
    assert(driver.calls==2 && store.state().rate_failures==0);
}
}
int main() {
    for (unsigned mismatch=0;mismatch<3;++mismatch) {
        Store store; Driver driver{store}; DeliveryChain<Store> chain(store);
        assert(!chain.configure(ip,mismatch==0?2:1,mismatch==1?-124:-123,
                                mismatch==2?2:1,true,0));
        assert(chain.step(driver,sample(0),0,true)==ChainResult::locked);
        assert(!store.writes && !driver.calls);
    }
    {
        Store store;
        auto state=store.state();
        state.kind=DeliveryKind::photo;
        assert(encode_delivery(state,store.data));
        Driver driver{store};
        DeliveryChain<Store> chain(store);
        assert(!chain.configure(ip,1,-123,1,true,0));
        assert(chain.step(driver,sample(0),0,true)==ChainResult::locked);
        assert(!store.writes && !driver.calls);
    }
    normal(); short_outage(); meter_notice(); observed_gap_cycle(); faults(); rate_limit();
    std::puts("Telegram delivery chain: PASS (persist-before-POST, dedup, rotation, failure, 429)");
}
