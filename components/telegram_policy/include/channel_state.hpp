#pragma once
#include "kyiv_time.hpp"
#include "voltage_text.hpp"
#include <cstdio>

namespace powerwatch {
// What the Telegram channel should show, built from two sources:
// - a confirmed Shelly reading (present, partial or absent);
// - the ping check: Shelly does not answer while the reference device
//   (on backup power) does. Shelly is fed from the checked mains, so this
//   means "probably no power". It must last suspect_hold_ms, because a
//   Shelly reboot or update looks the same for up to a minute.
// Gaps without any evidence keep the last state, so a short Wi-Fi or
// Shelly drop never posts anything.
struct ChannelStatus {
    MainsState state = MainsState::unknown;   // unknown until first evidence
    MainsState previous = MainsState::unknown;
    std::uint64_t sequence = 0;               // grows by one with every new message
    std::int64_t since_unix = 0;              // when this state began, 0 if unknown
    std::int64_t outage_seconds = 0;          // length of the outage that just ended
};

class ChannelTracker {
public:
    static constexpr std::uint64_t suspect_hold_ms = 120000;

    // measured: fresh confirmed Shelly state, unknown when there is none.
    // suspected: the ping check says "probably no power" right now.
    // unix_now: wall clock in seconds, 0 when it is not set yet.
    const ChannelStatus& update(MainsState measured, bool suspected,
                                std::uint64_t now_ms, std::int64_t unix_now) {
        if (!suspected || measured != MainsState::unknown) suspect_ms_ = 0;
        else if (!suspect_ms_) { suspect_ms_ = now_ms ? now_ms : 1; suspect_unix_ = unix_now; }
        auto next = measured;
        std::int64_t since = unix_now;
        if (next == MainsState::unknown && suspect_ms_ &&
            now_ms - suspect_ms_ >= suspect_hold_ms) {
            next = MainsState::absent;
            since = suspect_unix_;  // the outage began when Shelly went silent
        }
        if (next != MainsState::unknown && next != status_.state) change(next, since, unix_now);
        return status_;
    }
    const ChannelStatus& status() const { return status_; }

    // Asks for a new message about the same state, for example because the
    // voltage left its limits. The outage before it was already reported.
    void repost() {
        if (status_.state == MainsState::unknown) return;
        status_.previous = status_.state;
        status_.outage_seconds = 0;
        ++status_.sequence;
    }

private:
    void change(MainsState next, std::int64_t since, std::int64_t unix_now) {
        const bool was_out = status_.state == MainsState::absent;
        status_.outage_seconds = was_out && status_.since_unix && unix_now > status_.since_unix
            ? unix_now - status_.since_unix : 0;
        status_.previous = status_.state;
        status_.state = next;
        status_.since_unix = since;
        ++status_.sequence;
    }
    ChannelStatus status_{};
    std::uint64_t suspect_ms_ = 0;
    std::int64_t suspect_unix_ = 0;
};

namespace detail {
// Free space at the end of the message text.
inline char* tail(VoltageProjection& out) { return out.text.data() + out.size; }
inline std::size_t room(const VoltageProjection& out) { return out.text.size() - out.size; }

// Counts n bytes just written by snprintf; false when they did not fit.
inline bool wrote(VoltageProjection& out, int n) {
    if (n < 0 || static_cast<std::size_t>(n) >= room(out)) return false;
    out.size += static_cast<std::size_t>(n);
    return true;
}

inline bool append(VoltageProjection& out, const char* text) {
    return wrote(out, std::snprintf(tail(out), room(out), "%s", text));
}

// " з 14:05" in Kyiv time, or nothing when the time is unknown.
inline bool append_since(VoltageProjection& out, std::int64_t since_unix) {
    schedule::KyivLocal local{};
    if (!since_unix || !schedule::utc_to_kyiv(since_unix, local)) return true;
    return wrote(out, std::snprintf(tail(out), room(out), " з %02u:%02u",
                                    local.hour, local.minute));
}

// "\nНе було 2 год 10 хв" after an outage, or nothing.
inline bool append_outage(VoltageProjection& out, std::int64_t seconds) {
    const auto minutes = seconds / 60;
    if (minutes <= 0) return true;
    if (minutes < 60)
        return wrote(out, std::snprintf(tail(out), room(out), "\nНе було %lld хв",
                                        static_cast<long long>(minutes)));
    return wrote(out, std::snprintf(tail(out), room(out), "\nНе було %lld год %lld хв",
                                    static_cast<long long>(minutes / 60),
                                    static_cast<long long>(minutes % 60)));
}

inline bool append_phases(VoltageProjection& out, const Observation& o,
                          const VoltageLimits& limits) {
    if (!append(out, "\nНапруга")) return false;
    for (unsigned i = 0; i < 3; ++i) {
        const auto tenth = static_cast<unsigned>(std::lround(o.phases[i].volts * 10));
        if (!wrote(out, std::snprintf(tail(out), room(out), "\nL%u: %u.%u В%s", i + 1,
                                      tenth / 10, tenth % 10,
                                      voltage_note(o.phases[i].volts, limits))))
            return false;
    }
    return true;
}
}  // namespace detail

// Message text and delivery context for the channel. Present and partial
// need a fresh reading for the voltages; without one there is no text and
// nothing is sent until the reading comes back. The limits decide which
// voltages are marked as low or high. The note, for example the outage
// schedule, is added at the end; it is left out when there is no room.
inline VoltageProjection channel_projection(const ChannelStatus& status,
                                            const MeasurementSnapshot& fresh,
                                            std::uint64_t now, bool admitted,
                                            const VoltageLimits& limits = {},
                                            std::string_view note = {}) {
    VoltageProjection out{};
    if (!admitted || status.state == MainsState::unknown || !status.sequence) return out;
    out.context.admitted = true;
    out.context.observation_fresh = true;
    out.context.current = status.state;
    out.context.event_sequence = status.sequence;
    out.context.event = {status.previous == MainsState::unknown ? SupplyChange::baseline
                                                               : SupplyChange::transition,
                         status.previous, status.state, now, false};
    bool ok = true;
    if (status.state == MainsState::absent) {
        ok = detail::append(out, "Світла немає") && detail::append_since(out, status.since_unix);
    } else {
        if (!fresh.observation.received || fresh.state != status.state) return {};
        ok = detail::append(out, status.state == MainsState::present
                                     ? "Є світло" : "Світло є не на всіх фазах") &&
             detail::append_outage(out, status.outage_seconds) &&
             detail::append_phases(out, fresh.observation, limits);
    }
    if (!ok) return {};
    if (!note.empty() && note.size() + 1 < detail::room(out))
        detail::wrote(out, std::snprintf(detail::tail(out), detail::room(out), "\n%.*s",
                                         static_cast<int>(note.size()), note.data()));
    return out;
}
}  // namespace powerwatch
