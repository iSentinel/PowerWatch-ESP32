#include "boot_rebind.hpp"
#include <cassert>
#include <cstdio>
using namespace powerwatch;
int main() {
    using R=BootRebindResult;
    DeliveryState s{};
    s.initialized=true; s.bot_id=1; s.chat_id=-123; s.boot_id=5;
    s.acknowledged=9; s.attempt=11; s.message_id=42;
    s.cooldown_seconds=120; s.rate_failures=2; s.kind=DeliveryKind::photo;
    DeliveryRecord current{};
    assert(encode_delivery(s,current));
    const auto reviewed=current;
    assert(plan_boot_rebind(current,reviewed,6,-123,1,false).result==R::denied);
    assert(plan_boot_rebind(current,reviewed,5,-123,1,true).result==R::denied);
    assert(plan_boot_rebind(current,reviewed,0,-123,1,true).result==R::denied);
    assert(plan_boot_rebind(current,reviewed,6,-124,1,true).result==R::denied);
    assert(plan_boot_rebind(current,reviewed,6,-123,2,true).result==R::denied);
    auto plan=plan_boot_rebind(current,reviewed,6,-123,1,true);
    assert(plan.result==R::ready && current==reviewed);
    DeliveryState next{};
    assert(decode_delivery(plan.next,next));
    assert(next.boot_id==6 && next.acknowledged==0 && next.pending==MessageIntent::none);
    assert(next.message_id==42 && next.attempt==11 && next.cooldown_seconds==120 &&
           next.rate_failures==2 && next.kind==DeliveryKind::photo && next.bot_id==1 && next.chat_id==-123);
    MessageContext c{};
    c.admitted=c.observation_fresh=true; c.current=MainsState::present;
    c.event_sequence=1;
    c.event={SupplyChange::baseline,MainsState::unknown,MainsState::present,100,false};
    assert(plan_delivery(next,c,6,-123).next.pending==MessageIntent::edit);
    s.pending=MessageIntent::edit; s.pending_sequence=9;
    assert(encode_delivery(s,current));
    assert(plan_boot_rebind(current,reviewed,6,-123,1,true).result==R::denied);
    // An unfinished edit from the last boot is closed, not left for a person.
    plan=plan_boot_rebind(current,current,6,-123,1,true);
    assert(plan.result==R::ready && decode_delivery(plan.next,next));
    assert(next.pending==MessageIntent::none && next.message_id==42 &&
           next.rate_failures==3 && next.cooldown_seconds==failure_pause(3));
    // An unfinished create is kept for the admin and marked as coming from
    // the earlier boot. /sent then posts the state of this boot as new.
    s.pending=MessageIntent::create; s.rate_failures=0; s.cooldown_seconds=0;
    assert(encode_delivery(s,current));
    plan=plan_boot_rebind(current,current,6,-123,1,true);
    assert(plan.result==R::ready && decode_delivery(plan.next,next));
    assert(next.pending==MessageIntent::create && next.boot_id==6 &&
           next.pending_sequence==previous_boot_sequence && unknown_create(next));
    // The code stays the same across the reboot: same attempt and channel.
    CreateCode before{}, after{};
    assert(create_code(s,before) && create_code(next,after));
    assert(std::string_view(before.data())==after.data());
    auto older=s; --older.attempt;  // an answer to an earlier attempt
    CreateCode stale{};
    assert(create_code(older,stale) && !resolve_unknown_create(next,true,stale.data()));
    assert(resolve_unknown_create(next,true,after.data()) && next.pending==MessageIntent::none &&
           next.acknowledged==0 && next.message_id==0);
    assert(plan_delivery(next,c,6,-123).next.pending==MessageIntent::create);
    // Three rate limits in a row no longer need a manual check.
    s.pending=MessageIntent::none; s.pending_sequence=0; s.rate_failures=3; s.cooldown_seconds=1800;
    assert(encode_delivery(s,current));
    assert(plan_boot_rebind(current,current,6,-123,1,true).result==R::ready);
    s.rate_failures=2; s.attempt=std::numeric_limits<std::uint64_t>::max();
    assert(encode_delivery(s,current));
    assert(plan_boot_rebind(current,current,6,-123,1,true).result==R::manual_reconciliation);
    current[12]^=1;
    assert(plan_boot_rebind(current,current,6,-123,1,true).result==R::denied);
    std::puts("Telegram boot rebind proposal: PASS (scope, review, cooldown, unfinished edit closed, create kept, baseline)");
}
