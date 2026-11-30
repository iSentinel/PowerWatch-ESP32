#pragma once
#include <cstdint>

namespace powerwatch {
// One report per interval; never burst to catch up after a delayed loop.
class DiagnosticCadence {
public:
    explicit DiagnosticCadence(std::uint64_t interval_ms) : interval_(interval_ms) {}
    bool due(std::uint64_t now) {
        if (!seen_ || now < last_ || now - last_ >= interval_) {
            seen_ = true;
            last_ = now;
            return true;
        }
        return false;
    }
private:
    std::uint64_t interval_, last_ = 0;
    bool seen_ = false;
};
}
