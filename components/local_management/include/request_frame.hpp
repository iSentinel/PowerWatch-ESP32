#pragma once
#include "read_request.hpp"
#include <array>

namespace powerwatch::management {
enum class FrameState { incomplete, complete, rejected, consumed };

// Single-owner, one-shot accumulator. No heap and no network I/O.
// A complete header block is not proof that a peer will send no more bytes.
class RequestFrame {
public:
    RequestFrame()=default;
    RequestFrame(const RequestFrame&)=delete;
    RequestFrame& operator=(const RequestFrame&)=delete;
    FrameState append(std::string_view bytes);
    FrameState state() const { return state_; }
    bool consume(std::string_view authority,ReadRequest& out);
    void discard();
private:
    std::array<char,read_request_max> bytes_{};
    std::size_t size_=0;
    unsigned suffix_=0;
    FrameState state_=FrameState::incomplete;
};
}
