#include "delivery_chain.hpp"
#include "channel_state.hpp"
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
    bool complete=true, fail_ack=false, silent=false;
    int status=200;
    std::string_view body=R"({"ok":true,"result":{"message_id":10,"chat":{"id":-123}}})";
    BotResponseView post(const BotRequest& request) {
        ++calls;
        const auto s=store.state();
        assert(s.pending!=MessageIntent::none);
        assert(request.method==(s.pending==MessageIntent::create?"sendMessage":"editMessageText"));
        assert(request.size && request.json[request.size]==0);
        silent=std::string_view(request.json.data(),request.size).find("disable_notification")!=
               std::string_view::npos;
        if (fail_ack) store.fail=true;
        return {body,status,complete};
    }
    std::uint64_t now_ms() const { return now; }
};
// Channel message for a state with the given sequence; voltages 230 V.
VoltageProjection sample(std::uint64_t now,std::uint64_t seq=1,
                         MainsState current=MainsState::present,
                         MainsState previous=MainsState::unknown,float volts=230.0F) {
    MeasurementSnapshot m{};
    m.observation={{{{volts,true},{volts,true},{volts,true}}},now,true};
    m.published_ms=now; m.state=current;
    ChannelStatus status{current,previous,seq,0,0};
    return channel_projection(status,m,now,true);
}
void normal() {
    Store store; Driver driver{store}; DeliveryChain<Store> chain(store);
    assert(!chain.configure(ip,1,-123,1,false,0));
    assert(chain.configure(ip,1,-123,1,true,0));
    assert(chain.step(driver,VoltageProjection{},0)==ChainResult::idle);
    assert(chain.step(driver,sample(0),0)==ChainResult::delivered);
    assert(driver.calls==1 && store.writes==2 && store.state().message_id==10);
    driver.now=60000;
    auto same=sample(60000);
    same.silent=true;  // quiet hours began: not a reason to send again
    assert(chain.step(driver,same,60000)==ChainResult::idle && !driver.silent);
    driver.now=60001;
    assert(chain.step(driver,sample(60001,1,MainsState::present,MainsState::unknown,231),
                      60001)==ChainResult::delivered);  // voltage edit
    assert(driver.calls==2);
    // Power went off: a new "no power" message after the 60 s pause.
    driver.now=120001;
    driver.body=R"({"ok":true,"result":{"message_id":11,"chat":{"id":-123}}})";
    auto off=sample(120001,2,MainsState::absent,MainsState::present);
    off.silent=true;
    assert(chain.step(driver,off,120001)==ChainResult::delivered && driver.silent);
    assert(driver.calls==3 && store.state().message_id==11);
    // Power is back: another new message.
    driver.now=180001;
    driver.body=R"({"ok":true,"result":{"message_id":12,"chat":{"id":-123}}})";
    assert(chain.step(driver,sample(180001,3,MainsState::present,MainsState::absent),
                      180001)==ChainResult::delivered);
    assert(driver.calls==4 && store.state().message_id==12);
}
void faults() {
    // fault 0: NVS write fails before the send: locked, nothing sent.
    Store broken; Driver d{broken}; DeliveryChain<Store> locked(broken);
    assert(locked.configure(ip,1,-123,1,true,0));
    broken.fail=true;
    assert(locked.step(d,sample(0),0)==ChainResult::locked && !d.calls);
    // fault 1: an edit without a complete reply is dropped and tried again.
    Store store; Driver driver{store}; DeliveryChain<Store> chain(store);
    assert(chain.configure(ip,1,-123,1,true,0));
    assert(chain.step(driver,sample(0),0)==ChainResult::delivered);
    driver.complete=false;
    driver.now=60000;
    auto edit=sample(60000,1,MainsState::present,MainsState::unknown,231);
    assert(chain.step(driver,edit,60000)==ChainResult::cooldown && driver.calls==2);
    assert(store.state().pending==MessageIntent::none);
    driver.complete=true;
    driver.now=120000;
    assert(chain.step(driver,sample(120000,1,MainsState::present,MainsState::unknown,231),
                      120000)==ChainResult::delivered && driver.calls==3);
    // fault 2: the stored reply cannot be written: locked. The next start
    // keeps the unfinished create and waits for the admin.
    Store late; Driver ld{late}; DeliveryChain<Store> late_chain(late);
    assert(late_chain.configure(ip,1,-123,1,true,0));
    ld.fail_ack=true;
    assert(late_chain.step(ld,sample(0),0)==ChainResult::locked);
    assert(late.state().pending==MessageIntent::create);
    DeliveryChain<Store> recovery(late);
    late.fail=false;
    assert(recovery.configure(ip,1,-123,1,true,0));
    assert(late.state().pending==MessageIntent::create && recovery.waiting_for_admin());
    assert(recovery.step(ld,sample(1),1)==ChainResult::waiting && ld.calls==1);
    // The code from before the restart still names the same attempt.
    CreateCode code{};
    assert(create_code(late.state(),code) && recovery.create_code(code));
    assert(recovery.resolve_create(true,code.data(),2) && ld.calls==1);
}
CreateCode open_code(const DeliveryChain<Store>& chain) {
    CreateCode code{};
    assert(chain.create_code(code));
    return code;
}
// Telegram posted the new message but the answer was lost. The bot must
// not post it again by itself; the admin's /sent closes it.
void response_lost() {
    Store store; Driver driver{store}; DeliveryChain<Store> chain(store);
    assert(chain.configure(ip,1,-123,1,true,0));
    driver.complete=false;
    assert(chain.step(driver,sample(0),0)==ChainResult::waiting && driver.calls==1);
    assert(store.state().pending==MessageIntent::create);
    driver.complete=true;
    for (std::uint64_t t=1000;t<4000000;t+=600000) {  // about an hour: no repeat
        driver.now=t;
        assert(chain.step(driver,sample(t),t)==ChainResult::waiting);
    }
    assert(driver.calls==1);
    driver.now=4000000;
    const auto code=open_code(chain);
    // The code names bot, channel and attempt: change any one, it differs.
    for (unsigned part=0;part<3;++part) {
        auto other=store.state();
        if (part==0) ++other.bot_id;
        if (part==1) --other.chat_id;
        if (part==2) ++other.attempt;
        CreateCode foreign{};
        assert(create_code(other,foreign));
        assert(std::string_view(foreign.data())!=code.data());
        assert(!chain.resolve_create(true,foreign.data(),driver.now));
    }
    // No code, a made-up code or one for another attempt change nothing.
    assert(!chain.resolve_create(true,"",driver.now));
    assert(!chain.resolve_create(true,"2-0000",driver.now) && chain.waiting_for_admin());
    assert(chain.resolve_create(true,code.data(),driver.now) && !chain.waiting_for_admin());
    assert(store.state().pending==MessageIntent::none && store.state().acknowledged==1);
    // A second admin answers late with the same code: nothing changes.
    assert(!chain.resolve_create(false,code.data(),driver.now));
    driver.now+=60000;
    assert(chain.step(driver,sample(driver.now),driver.now)==ChainResult::idle);
    assert(driver.calls==1);  // same state: not posted twice
    driver.now+=1;
    assert(chain.step(driver,sample(driver.now,2,MainsState::absent,MainsState::present),
                      driver.now)==ChainResult::delivered && driver.calls==2);
}
// The admin says the message is not in the channel: it is sent again.
// The answer to an earlier unclear message cannot close a later one.
void resend() {
    Store store; Driver driver{store}; DeliveryChain<Store> chain(store);
    assert(chain.configure(ip,1,-123,1,true,0));
    driver.complete=false;
    assert(chain.step(driver,sample(0),0)==ChainResult::waiting);
    const auto first=open_code(chain);
    assert(chain.resolve_create(false,first.data(),1000));
    driver.now=61000;
    assert(chain.step(driver,sample(61000),61000)==ChainResult::waiting && driver.calls==2);
    const auto second=open_code(chain);
    assert(std::string_view(first.data())!=std::string_view(second.data()));
    assert(!chain.resolve_create(true,first.data(),61001) && chain.waiting_for_admin());
    driver.complete=true;
    assert(chain.resolve_create(false,second.data(),62000));
    driver.now=121999;
    assert(chain.step(driver,sample(121999),121999)==ChainResult::idle && driver.calls==2);
    driver.now=122000;
    assert(chain.step(driver,sample(122000),122000)==ChainResult::delivered);
    assert(driver.calls==3 && store.state().message_id==10);
}
void rate_limit() {
    Store store; Driver driver{store}; DeliveryChain<Store> chain(store);
    assert(chain.configure(ip,1,-123,1,true,0));
    driver.status=429;
    driver.body=R"({"ok":false,"error_code":429,"description":"fixture","parameters":{"retry_after":120}})";
    assert(chain.step(driver,sample(0),0)==ChainResult::cooldown);
    assert(store.state().cooldown_seconds==120 && store.state().pending==MessageIntent::none);
    assert(chain.step(driver,sample(119999),119999)==ChainResult::idle);
    assert(driver.calls==1);
    driver.now=120000;
    driver.status=200;
    driver.body=R"({"ok":true,"result":{"message_id":10,"chat":{"id":-123}}})";
    assert(chain.step(driver,sample(120000),120000)==ChainResult::delivered);
    assert(driver.calls==2 && store.state().rate_failures==0);
}
}
int main() {
    for (unsigned mismatch=0;mismatch<3;++mismatch) {
        Store store; Driver driver{store}; DeliveryChain<Store> chain(store);
        assert(!chain.configure(ip,mismatch==0?2:1,mismatch==1?-124:-123,
                                mismatch==2?2:1,true,0));
        assert(chain.step(driver,sample(0),0)==ChainResult::locked);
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
        assert(chain.step(driver,sample(0),0)==ChainResult::locked);
        assert(!store.writes && !driver.calls);
    }
    normal(); faults(); rate_limit(); response_lost(); resend();
    std::puts("Telegram delivery chain: PASS (persist-before-POST, dedup, outage and return, retry after failure, 429, lost reply waits for admin, codes: wrong, old, second admin, reboot)");
}
