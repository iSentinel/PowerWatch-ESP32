#pragma once

#include <cstddef>

namespace powerwatch {

// Recognize the exact two-byte Healthchecks response without storing a body.
// Accept arbitrary chunk boundaries; reject extra or malformed data.
class OkReply {
public:
    void consume(const char* data, std::size_t length) {
        if (bad_ || (!data && length != 0) || length > 2 - used_) {
            bad_ = true;
            return;
        }
        constexpr char expected[] = "OK";
        for (std::size_t i = 0; i < length; ++i) {
            if (data[i] != expected[used_++]) {
                bad_ = true;
                return;
            }
        }
    }
    bool matches() const { return !bad_ && used_ == 2; }
private:
    std::size_t used_ = 0;
    bool bad_ = false;
};

constexpr bool healthchecks_accepted(bool transport_ok, bool cleanup_ok,
                                     int status, bool exact_ok) {
    return transport_ok && cleanup_ok && status == 200 && exact_ok;
}
}
