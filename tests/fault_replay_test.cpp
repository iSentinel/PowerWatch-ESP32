// Replay faults of the home network minute by minute with made-up answers.
// The real code of the board decides what the screen shows. The main rule:
// a fault of the network or of the meter must never look like a power cut.
#include "hybrid_display.hpp"
#include "paired_ping.hpp"
#include <cassert>
#include <cstdio>
#include <string_view>

using namespace powerwatch;

namespace {
constexpr IPv4 meter_ip{192, 168, 1, 10}, router_ip{192, 168, 1, 1};
constexpr std::uint64_t step_ms = 100;  // pause of the real tasks

// What happens at home. Shelly has no backup power, the board has.
struct Home {
    bool power = true;
    bool wifi = true;
    bool router = true;
    bool shelly = true;            // false while Shelly restarts
    bool all_phases = true;        // false: the answer has no L3
    std::uint64_t answer_ms = 50;  // how long Shelly takes to answer

    bool shelly_answers() const { return power && shelly; }
};

class Board {
public:
    explicit Board(Home& home) : home_(home) {}

    // Let the time pass. After each step the screen must follow the rules.
    void run(unsigned seconds) {
        suspected_ = false;
        blank_ = false;
        for (const auto end = now_ + seconds * 1000ULL; now_ < end; now_ += step_ms) {
            step_shelly();
            step_ping();
            check_screen();
        }
    }

    MonitorModel screen() const {
        const HybridConfig config{true, true, true, meter_ip, router_ip, {}};
        return hybrid_display_model(config, {meter_ip, measured_}, pinged_, now_, home_.wifi);
    }

    bool shows(MonitorStatus status) const { return screen().status == status; }
    bool no_voltage() const {
        for (const auto& text : screen().voltage)
            if (std::string_view(text.data()) != "--.- V") return false;
        return true;
    }
    // Did this happen at any moment of the last run()?
    bool suspected() const { return suspected_; }
    bool was_blank() const { return blank_; }

private:
    // Like the Shelly task: it waits for the answer and only then goes on.
    void step_shelly() {
        if (now_ < shelly_busy_until_) return;
        if (reading_) {
            const Phase l3{231, home_.all_phases};
            runtime_.finish({{{{230, true}, {229, true}, l3}}, started_, true},
                            answered_ && home_.shelly_answers(), true, now_, home_.wifi);
            reading_ = false;
        } else if (runtime_.begin(now_, home_.wifi)) {
            reading_ = true;
            started_ = now_;
            answered_ = home_.shelly_answers();
            // Without an answer the request ends after one second.
            shelly_busy_until_ = now_ + (answered_ ? home_.answer_ms : 1000);
            return;
        }
        measured_ = runtime_.snapshot(now_);
    }

    // Like the ping task: first Shelly, then the router.
    void step_ping() {
        if (now_ < ping_busy_until_) return;
        const auto sample = [](bool reply) { return reply ? PingSample::reply : PingSample::timeout; };
        if (pinging_) {
            ping_.finish(sample(home_.shelly_answers()), sample(home_.router), true, now_, home_.wifi);
            pinging_ = false;
        } else if (ping_.begin(now_, home_.wifi)) {
            pinging_ = true;
            ping_busy_until_ = now_ + (home_.shelly_answers() ? 100 : 1000) + (home_.router ? 100 : 1000);
            return;
        }
        pinged_ = ping_.snapshot(now_);
    }

    // These rules hold in every scenario and at every moment.
    void check_screen() {
        const auto view = screen();
        suspected_ |= view.status == MonitorStatus::suspected_outage;
        blank_ |= no_voltage();
        // Shelly never measured zero here, so "no power" would be invented.
        assert(view.status != MonitorStatus::absent && view.status != MonitorStatus::partial);
        if (!home_.wifi) assert(view.status == MonitorStatus::unknown && no_voltage());
    }

    Home& home_;
    MeasurementRuntime runtime_{};
    PairedPing ping_{meter_ip, router_ip};
    MeasurementSnapshot measured_{};
    PairedPingSnapshot pinged_{};
    std::uint64_t now_ = 1000, started_ = 0, shelly_busy_until_ = 0, ping_busy_until_ = 0;
    bool reading_ = false, answered_ = false, pinging_ = false;
    bool suspected_ = false, blank_ = false;
};

// Start a board at home where everything works.
void warm_up(Board& board) {
    board.run(120);
    assert(board.shows(MonitorStatus::present) && !board.suspected());
}

// After the fault is over, the board must recover without a restart.
void recovers(Board& board) {
    board.run(120);
    assert(board.shows(MonitorStatus::present) && !board.no_voltage());
}

void slow_answers() {
    Home home;
    Board board(home);
    warm_up(board);
    home.answer_ms = 2800;  // slow, but still in time
    board.run(600);
    assert(board.shows(MonitorStatus::present) && !board.was_blank());
    home.answer_ms = 3500;  // too late, such a reading is thrown away
    board.run(600);
    assert(board.no_voltage() && !board.suspected());
    home.answer_ms = 50;
    recovers(board);
}

void incomplete_answers() {
    Home home;
    Board board(home);
    warm_up(board);
    home.all_phases = false;
    board.run(600);
    const auto view = board.screen();
    assert(view.status == MonitorStatus::unknown && !board.suspected());
    assert(std::string_view(view.voltage[0].data()) == "230.0 V");
    assert(std::string_view(view.voltage[2].data()) == "--.- V");
    home.all_phases = true;
    recovers(board);
}

void lost_wifi() {
    Home home;
    Board board(home);
    warm_up(board);
    home.wifi = false;
    board.run(600);
    assert(!board.suspected());
    home.wifi = true;
    recovers(board);
}

// The router is silent too, so nobody can tell where the fault is.
void lost_router() {
    Home home;
    Board board(home);
    warm_up(board);
    home.router = home.shelly = false;
    board.run(600);
    assert(board.shows(MonitorStatus::unknown) && !board.suspected());
    home.router = home.shelly = true;
    recovers(board);
}

// Try many start times: the pings may fall anywhere in the restart.
void short_shelly_restart() {
    for (unsigned shift = 0; shift < 21; ++shift) {
        Home home;
        Board board(home);
        warm_up(board);
        board.run(shift);
        home.shelly = false;
        board.run(30);
        assert(board.no_voltage() && !board.suspected());
        home.shelly = true;
        recovers(board);
        assert(!board.suspected());
    }
}

void real_power_cut() {
    Home home;
    Board board(home);
    warm_up(board);
    home.power = false;
    board.run(120);
    assert(board.shows(MonitorStatus::suspected_outage) && board.no_voltage());
    // The Wi-Fi drops for a minute during the power cut.
    home.wifi = false;
    board.run(60);
    home.wifi = true;
    board.run(120);
    assert(board.shows(MonitorStatus::suspected_outage));
    home.power = true;
    recovers(board);
}
}  // namespace

int main() {
    slow_answers();
    incomplete_answers();
    lost_wifi();
    lost_router();
    short_shelly_restart();
    real_power_cut();
    std::puts("Fault replay: PASS (slow, incomplete, Wi-Fi, router, Shelly restart, power cut)");
}
