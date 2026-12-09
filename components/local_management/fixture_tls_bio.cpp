#include "fixture_tls_bio.hpp"
#include <algorithm>

namespace powerwatch::management {
bool FixtureTlsBio::bind(void* context,Send send,Receive receive) {
    if (bound_ || closed_) return false;
    if (!context || !send || !receive || !gate_ || !gate_(gate_context_)) {
        close();
        return false;
    }
    context_=context;
    send_=send;
    receive_=receive;
    bound_=true;
    return true;
}
void FixtureTlsBio::close() {
    closed_=true;
    context_=nullptr;
    send_=nullptr;
    receive_=nullptr;
}
bool FixtureTlsBio::allowed() {
    if (!closed_ && bound_ && gate_ && gate_(gate_context_)) return true;
    close();
    return false;
}
int FixtureTlsBio::finish(int result,std::size_t requested,bool reading) {
    if (!allowed()) return -1;
    if (result==MBEDTLS_ERR_SSL_WANT_READ || result==MBEDTLS_ERR_SSL_WANT_WRITE)
        return result;
    if (result>0 && static_cast<std::size_t>(result)<=requested) return result;
    close();
    return reading && result==0?0:-1;
}
int FixtureTlsBio::send(void* self,const unsigned char* data,std::size_t size) {
    if (!self) return -1;
    auto& bio=*static_cast<FixtureTlsBio*>(self);
    if (!data || !size || !bio.allowed()) { bio.close(); return -1; }
    const auto requested=std::min(size,max_transfer);
    return bio.finish(bio.send_(bio.context_,data,requested),requested,false);
}
int FixtureTlsBio::receive(void* self,unsigned char* data,std::size_t size) {
    if (!self) return -1;
    auto& bio=*static_cast<FixtureTlsBio*>(self);
    if (!data || !size || !bio.allowed()) { bio.close(); return -1; }
    const auto requested=std::min(size,max_transfer);
    return bio.finish(bio.receive_(bio.context_,data,requested),requested,true);
}
}
