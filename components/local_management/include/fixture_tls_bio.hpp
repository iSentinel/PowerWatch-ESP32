#pragma once
#include <cstddef>
#include "mbedtls/ssl.h"

namespace powerwatch::management {
// Nonblocking BIO boundary for an exclusively owned QA session.
// Underlying callbacks must themselves be nonblocking and must not reenter.
class FixtureTlsBio {
public:
    using Gate=bool (*)(void*);
    using Send=int (*)(void*,const unsigned char*,std::size_t);
    using Receive=int (*)(void*,unsigned char*,std::size_t);
    static constexpr std::size_t max_transfer=1024;
    FixtureTlsBio(Gate gate,void* gate_context):gate_(gate),gate_context_(gate_context) {}
    FixtureTlsBio(const FixtureTlsBio&)=delete;
    FixtureTlsBio& operator=(const FixtureTlsBio&)=delete;
    bool bind(void* context,Send send,Receive receive);
    static int send(void* self,const unsigned char* data,std::size_t size);
    static int receive(void* self,unsigned char* data,std::size_t size);
    void close();
private:
    bool allowed();
    int finish(int result,std::size_t requested,bool reading);
    Gate gate_;
    void* gate_context_;
    void* context_=nullptr;
    Send send_=nullptr;
    Receive receive_=nullptr;
    bool bound_=false,closed_=false;
};
}
