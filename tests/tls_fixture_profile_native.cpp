#include "mbedtls/ssl.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <sys/socket.h>

extern "C" void app_main();
extern "C" bool pw_tls_fixture_qa_compile_anchor();
namespace {
unsigned markers=0,contexts=0;
}
void record_stack_log(bool unavailable,const char* tag,const char* format,...) {
    assert(!unavailable && std::strcmp(tag,"pw_tls_qa")==0);
    assert(std::strcmp(format,"TLS fixture QA DISARMED; no automatic invocation")==0);
    ++markers;
}
extern "C" void __real_mbedtls_ssl_init(mbedtls_ssl_context*);
extern "C" void __wrap_mbedtls_ssl_init(mbedtls_ssl_context* ssl) {
    ++contexts;
    __real_mbedtls_ssl_init(ssl);
}
extern "C" int __wrap_socket(int,int,int) {
    assert(false && "unexpected socket creation");
    return -1;
}
extern "C" int __wrap_connect(int,const sockaddr*,socklen_t) {
    assert(false && "unexpected socket connection");
    return -1;
}
int main() {
    app_main();
    assert(markers==1 && contexts==0);
    assert(pw_tls_fixture_qa_compile_anchor());
    assert(contexts==1 && markers==1);
    assert(pw_tls_fixture_qa_compile_anchor());
    assert(contexts==2 && markers==1);
    std::puts("Native disarmed TLS QA startup: PASS (no automatic TLS init or socket)");
}
