#pragma once
#include <cstdint>

namespace powerwatch {

class ButtonDebounce {
public:
    explicit ButtonDebounce(std::uint64_t delay_ms) : delay_(delay_ms) {}

    // An already-held boot button is ignored until released.
    bool update(bool pressed, std::uint64_t now_ms) {
        if (!initialized_ || now_ms < since_) {
            initialized_ = true;
            candidate_ = stable_ = pressed;
            since_ = now_ms;
            return false;
        }
        if (pressed != candidate_) {
            candidate_ = pressed;
            since_ = now_ms;
        }
        if (candidate_ != stable_ && now_ms - since_ >= delay_) {
            stable_ = candidate_;
            return stable_;
        }
        return false;
    }

private:
    std::uint64_t delay_, since_ = 0;
    bool initialized_ = false, candidate_ = false, stable_ = false;
};

}
