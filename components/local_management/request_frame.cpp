#include "request_frame.hpp"

namespace powerwatch::management {
void RequestFrame::discard() {
    bytes_.fill(0);
    size_=0; suffix_=0;
    state_=FrameState::rejected;
}
FrameState RequestFrame::append(std::string_view input) {
    if(state_==FrameState::rejected || state_==FrameState::consumed)
        return state_;
    if(input.empty()) return state_;
    if(state_!=FrameState::incomplete || input.size()>bytes_.size()-size_) {
        discard(); return state_;
    }
    constexpr std::string_view end="\r\n\r\n";
    for(std::size_t i=0;i<input.size();++i) {
        const auto c=input[i];
        bytes_[size_++]=c;
        if(c==end[suffix_]) ++suffix_;
        else suffix_=c=='\r'?1:0;
        if(suffix_==end.size()) {
            if(i+1!=input.size()) discard();
            else state_=FrameState::complete;
            return state_;
        }
    }
    if(size_==bytes_.size()) discard();
    return state_;
}
bool RequestFrame::consume(std::string_view authority,ReadRequest& out) {
    out={};
    if(state_!=FrameState::complete ||
       !parse_read_request({bytes_.data(),size_},authority,out)) {
        discard(); return false;
    }
    bytes_.fill(0);
    size_=0; suffix_=0;
    state_=FrameState::consumed;
    return true;
}
}
