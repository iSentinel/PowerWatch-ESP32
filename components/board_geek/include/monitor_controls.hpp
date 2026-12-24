#pragma once
#include "monitor_model.hpp"
#include <cstdint>

namespace powerwatch {
enum class MonitorAction { none, backlight, screen };
enum class MonitorPage { pattern, voltage, schedule };
inline MonitorPage next_monitor_page(MonitorPage page,bool schedule_preview) {
    switch(page) {
    case MonitorPage::pattern: return MonitorPage::voltage;
    case MonitorPage::voltage:
        return schedule_preview?MonitorPage::schedule:MonitorPage::pattern;
    default: return MonitorPage::pattern;
    }
}

// Debounce both edges. Ignore a button held at boot; emit once on release.
class MonitorControls {
public:
    MonitorAction update(bool pressed, std::uint64_t now) {
        if (!initialized_ || now < last_) {
            initialized_ = true;
            candidate_ = stable_ = pressed;
            armed_ = !pressed;
            since_ = now;
            last_ = now;
            return MonitorAction::none;
        }
        last_ = now;
        if (candidate_ != pressed) {
            candidate_ = pressed;
            since_ = now;
        }
        if (candidate_ == stable_ || now - since_ < 40) return MonitorAction::none;
        stable_ = candidate_;
        if (stable_) {
            started_ = now;
            return MonitorAction::none;
        }
        if (!armed_) {
            armed_ = true;
            return MonitorAction::none;
        }
        return now - started_ >= 1000 ? MonitorAction::screen : MonitorAction::backlight;
    }

private:
    bool initialized_ = false, candidate_ = false, stable_ = false, armed_ = false;
    std::uint64_t last_ = 0, since_ = 0, started_ = 0;
};

inline bool same_monitor(const MonitorModel& a, const MonitorModel& b) {
    return a.voltage == b.voltage && a.status == b.status && a.network == b.network &&
           a.since == b.since && a.telegram == b.telegram;
}

class MonitorRefresh {
public:
    bool due(const MonitorModel& model, std::uint64_t now) const {
        if (!valid_) return true;
        return now >= last_ && now - last_ >= 500 && !same_monitor(model, previous_);
    }
    void displayed(const MonitorModel& model, std::uint64_t now) {
        previous_ = model;
        last_ = now;
        valid_ = true;
    }
    void invalidate() { valid_ = false; }
private:
    MonitorModel previous_{};
    std::uint64_t last_ = 0;
    bool valid_ = false;
};
}
