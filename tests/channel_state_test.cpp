// Host test for the channel state: which evidence changes it, how long
// a "probably no power" must last, voltage alerts, and the message texts.
#include "channel_state.hpp"
#include "quiet_hours.hpp"
#include "voltage_alert.hpp"
#include <cassert>
#include <cstdio>
#include <string>
using namespace powerwatch;

namespace {
using M = MainsState;
// 2026-12-24 12:00:00 UTC = 14:00 in Kyiv (winter, UTC+2).
constexpr std::int64_t noon = 1798113600;

MeasurementSnapshot reading(M state, float volts = 230.0F) {
    MeasurementSnapshot m{};
    m.observation = {{{{volts, true}, {volts, true}, {volts, true}}}, 1, true};
    m.state = state;
    return m;
}

std::string text(const ChannelStatus& s, const MeasurementSnapshot& m) {
    return std::string(channel_projection(s, m, 1, true).view());
}

void evidence() {
    ChannelTracker t;
    assert(t.update(M::unknown, false, 0, noon).sequence == 0);  // nothing yet
    assert(t.update(M::present, false, 1000, noon).state == M::present);
    assert(t.status().sequence == 1 && t.status().previous == M::unknown);
    // A short gap keeps the state; so does a short ping-only outage.
    assert(t.update(M::unknown, false, 2000, noon).state == M::present);
    assert(t.update(M::unknown, true, 3000, noon + 60).state == M::present);
    assert(t.update(M::unknown, true, 3000 + ChannelTracker::suspect_hold_ms - 1, noon).state ==
           M::present);
    // After the hold the outage counts from when Shelly went silent.
    const auto& out = t.update(M::unknown, true, 3000 + ChannelTracker::suspect_hold_ms, noon + 200);
    assert(out.state == M::absent && out.sequence == 2 && out.since_unix == noon + 60);
    // Shelly is back: power on, the outage length is known.
    const auto& back = t.update(M::present, false, 400000, noon + 60 + 2 * 3600 + 600);
    assert(back.state == M::present && back.sequence == 3 && back.outage_seconds == 2 * 3600 + 600);
    // A reading resets the suspicion timer.
    t.update(M::unknown, true, 500000, noon);
    t.update(M::present, false, 500001, noon);
    assert(t.update(M::unknown, true, 500002 + ChannelTracker::suspect_hold_ms - 2, noon).state ==
           M::present);
    // A measured outage needs no hold.
    assert(t.update(M::absent, false, 600000, noon).state == M::absent);
    assert(t.status().sequence == 4);
}

void texts() {
    ChannelStatus on{M::present, M::unknown, 1, noon, 0};
    assert(text(on, reading(M::present)) ==
           "Є світло\nНапруга\nL1: 230.0 В\nL2: 230.0 В\nL3: 230.0 В");
    on.previous = M::absent;
    on.outage_seconds = 2 * 3600 + 10 * 60;
    assert(text(on, reading(M::present, 200)).rfind("Є світло\nНе було 2 год 10 хв\nНапруга\n"
                                                    "L1: 200.0 В (низька)", 0) == 0);
    // Own limits: 200 V is normal and 230 V is high.
    const VoltageLimits own{30, 190, 220};
    const auto marked = [&](float volts) {
        return std::string(channel_projection(on, reading(M::present, volts), 1, true, own).view());
    };
    assert(marked(200).find("(") == std::string::npos);
    assert(marked(230).find("L1: 230.0 В (висока)") != std::string::npos);
    // A note goes to the end of every message. One that does not fit is left out.
    const auto noted = [](const ChannelStatus& s, const MeasurementSnapshot& m, const std::string& note) {
        return std::string(channel_projection(s, m, 1, true, {}, note).view());
    };
    assert(noted(on, reading(M::present), "Графік") == text(on, reading(M::present)) + "\nГрафік");
    assert(noted({M::absent, M::present, 2, noon, 0}, {}, "Графік") == "Світла немає з 14:00\nГрафік");
    assert(noted(on, reading(M::present), std::string(600, 'x')) == text(on, reading(M::present)));
    on.outage_seconds = 59;
    assert(text(on, reading(M::present)).find("Не було") == std::string::npos);
    ChannelStatus off{M::absent, M::present, 2, noon, 0};
    assert(text(off, reading(M::unknown)) == "Світла немає з 14:00");
    off.since_unix = 0;
    assert(text(off, {}) == "Світла немає");
    ChannelStatus partial{M::partial, M::present, 3, noon, 0};
    assert(text(partial, reading(M::partial)).rfind("Світло є не на всіх фазах\nНапруга", 0) == 0);
}

void no_text() {
    ChannelStatus on{M::present, M::unknown, 1, noon, 0};
    assert(!channel_projection(on, {}, 1, true).context.admitted);       // no fresh reading
    assert(!channel_projection(on, reading(M::absent), 1, true).size);   // reading disagrees
    assert(!channel_projection(on, reading(M::present), 1, false).context.admitted);
    assert(!channel_projection(ChannelStatus{}, reading(M::present), 1, true).context.admitted);
    const auto p = channel_projection(on, reading(M::present), 7, true);
    assert(p.context.event.change == SupplyChange::baseline && p.context.event_sequence == 1);
}

// Readings of one phase, one second apart. Returns the number of alerts.
unsigned feed(VoltageAlert& alert, std::uint64_t& now, float volts, unsigned seconds) {
    unsigned alerts = 0;
    auto o = reading(M::present).observation;
    o.phases[1].volts = volts;
    for (unsigned i = 0; i < seconds; ++i, now += 1000) alerts += alert.update(o, {}, now);
    return alerts;
}

void voltage_alerts() {
    VoltageAlert alert;
    std::uint64_t now = 1000;
    assert(!feed(alert, now, 200, 15) && !feed(alert, now, 230, 1));  // a short dip
    assert(!feed(alert, now, 0, 60));                                  // no power on a phase
    assert(feed(alert, now, 200, 60) == 1);                            // once per alert
    // Near the limit or for a short time is not normal again.
    assert(!feed(alert, now, 208, 700) && !feed(alert, now, 200, 60));
    assert(!feed(alert, now, 230, 30) && !feed(alert, now, 200, 60));
    // A high voltage right after a normal one waits for the end of the pause.
    VoltageAlert second;
    now = 1000;
    assert(feed(second, now, 200, 16) == 1);
    const auto pause_end = now - 1000 + VoltageAlert::pause_ms;
    assert(!feed(second, now, 230, 31) && !feed(second, now, 260, 60));
    now = pause_end - 1000;
    assert(!feed(second, now, 260, 1) && feed(second, now, 260, 1) == 1);
    // A gap without readings starts the count again.
    VoltageAlert gap;
    assert(!feed(gap, now, 200, 10) && !gap.update({}, {}, now) && !feed(gap, now, 200, 15));
}

// Limits closer together than twice the margin still tell good from bad.
void narrow_limits() {
    const VoltageLimits limits{30, 229, 231};
    const auto feed_narrow = [&](VoltageAlert& alert, std::uint64_t& now, float volts) {
        unsigned alerts = 0;
        for (unsigned i = 0; i < 60; ++i, now += 1000)
            alerts += alert.update(reading(M::present, volts).observation, limits, now);
        return alerts;
    };
    VoltageAlert alert;
    std::uint64_t now = 1000;
    assert(feed_narrow(alert, now, 200) == 1);
    now += VoltageAlert::pause_ms;  // from here a second alert would be allowed
    assert(!feed_narrow(alert, now, 200) && !feed_narrow(alert, now, 229.2F));
    assert(!feed_narrow(alert, now, 200));  // it is still the same alert
    assert(!feed_narrow(alert, now, 230) && feed_narrow(alert, now, 200) == 1);
}

// A phase without a value does not prove that the voltage is normal again.
void unreadable_phase() {
    VoltageAlert alert;
    std::uint64_t now = 1000;
    assert(feed(alert, now, 200, 16) == 1);
    now += VoltageAlert::pause_ms;
    auto o = reading(M::present).observation;
    o.phases[1].valid = false;
    for (unsigned i = 0; i < 60; ++i, now += 1000) assert(!alert.update(o, {}, now));
    assert(!feed(alert, now, 200, 60));  // still the same alert
    // The count of normal readings starts again after such a gap.
    assert(!feed(alert, now, 230, 20) && !alert.update(o, {}, now) && !feed(alert, now, 230, 20));
    assert(!feed(alert, now, 200, 60));
    assert(!feed(alert, now, 230, 31) && feed(alert, now, 200, 16) == 1);
}

// An alert makes a new message about the same state.
void alert_message() {
    ChannelTracker t;
    t.repost();
    assert(!t.status().sequence);  // nothing is known yet
    t.update(M::absent, false, 1000, noon);
    t.update(M::present, false, 2000, noon + 3600);
    t.repost();
    const auto low = channel_projection(t.status(), reading(M::present, 200), 1, true);
    assert(low.context.event_sequence == 3 && low.context.event.change == SupplyChange::transition);
    assert(low.view().rfind("Є світло\nНапруга\nL1: 200.0 В (низька)", 0) == 0);
    auto context = low.context;
    context.previous_sequence = 2;
    context.identity_known = true;
    assert(message_intent(context) == MessageIntent::create);
    assert(t.update(M::present, false, 3000, noon + 3700).sequence == 3);
}

void quiet_hours() {
    const auto at = [](int hour) { return noon + (hour - 14) * 3600; };  // noon UTC is 14:00
    constexpr QuietHours night{23, 7}, day{9, 17}, off{};
    assert(night.contains(at(23)) && night.contains(at(0)) && night.contains(at(7) - 1));
    assert(!night.contains(at(23) - 1) && !night.contains(at(7)) && !night.contains(at(14)));
    assert(day.contains(at(9)) && !day.contains(at(17)) && !day.contains(at(8)));
    assert(!off.contains(at(0)) && !night.contains(0));  // turned off, unknown time
}
}  // namespace

int main() {
    evidence();
    texts();
    no_text();
    voltage_alerts();
    narrow_limits();
    unreadable_phase();
    alert_message();
    quiet_hours();
    std::puts("Telegram channel state: PASS (evidence, outage hold, texts, Kyiv time, voltage alerts, quiet hours)");
}
