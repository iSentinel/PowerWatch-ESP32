#include "mbedtls_reader.hpp"
#include "fixture_tls_pin.hpp"
#include "fixture_tls_handshake.hpp"
#include "fixture_tls_context.hpp"
#include <vector>
#include <iterator>
#include "mbedtls/ctr_drbg.h"
#include "mbedtls/entropy.h"
#include "mbedtls/pk.h"
#include "mbedtls/version.h"
#include "mbedtls/x509_crt.h"
#if defined(MBEDTLS_PSA_CRYPTO_C)
#include "psa/crypto.h"
#endif
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <fstream>
#include <string>

namespace {
using namespace powerwatch;
using namespace powerwatch::management;
struct Pipe {
    std::array<unsigned char,65536> bytes{};
    std::size_t used=0;
};
struct Wire { Pipe& in; Pipe& out; };
int send(void* context,const unsigned char* data,std::size_t count) {
    auto& pipe=static_cast<Wire*>(context)->out;
    if(count>pipe.bytes.size()-pipe.used) return MBEDTLS_ERR_SSL_WANT_WRITE;
    std::memcpy(pipe.bytes.data()+pipe.used,data,count);
    pipe.used+=count;
    return static_cast<int>(count);
}
int receive(void* context,unsigned char* data,std::size_t count) {
    auto& pipe=static_cast<Wire*>(context)->in;
    if(!pipe.used) return MBEDTLS_ERR_SSL_WANT_READ;
    count=std::min(count,pipe.used);
    std::memcpy(data,pipe.bytes.data(),count);
    pipe.used-=count;
    std::memmove(pipe.bytes.data(),pipe.bytes.data()+count,pipe.used);
    return static_cast<int>(count);
}
struct Endpoint {
    mbedtls_entropy_context entropy;
    mbedtls_ctr_drbg_context random;
    mbedtls_x509_crt trust,cert;
    mbedtls_pk_context key;
    mbedtls_ssl_config config;
    mbedtls_ssl_context ssl;
    Endpoint() {
        mbedtls_entropy_init(&entropy);
        mbedtls_ctr_drbg_init(&random);
        mbedtls_x509_crt_init(&trust); mbedtls_x509_crt_init(&cert);
        mbedtls_pk_init(&key);
        mbedtls_ssl_config_init(&config); mbedtls_ssl_init(&ssl);
    }
    Endpoint(const Endpoint&)=delete;
    Endpoint& operator=(const Endpoint&)=delete;
    ~Endpoint() {
        mbedtls_ssl_free(&ssl); mbedtls_ssl_config_free(&config);
        mbedtls_pk_free(&key);
        mbedtls_x509_crt_free(&cert); mbedtls_x509_crt_free(&trust);
        mbedtls_ctr_drbg_free(&random); mbedtls_entropy_free(&entropy);
    }
    void configure(int role,const std::string& ca,const std::string& credential,
                   Wire& wire,const char* hostname,FixtureTlsPin* pin=nullptr,
                   bool require_peer=true) {
        assert(mbedtls_ctr_drbg_seed(&random,mbedtls_entropy_func,&entropy,
            nullptr,0)==0);
        assert(mbedtls_x509_crt_parse_file(&trust,ca.c_str())==0);
        assert(mbedtls_ssl_config_defaults(&config,role,MBEDTLS_SSL_TRANSPORT_STREAM,
            MBEDTLS_SSL_PRESET_DEFAULT)==0);
        mbedtls_ssl_conf_rng(&config,mbedtls_ctr_drbg_random,&random);
        mbedtls_ssl_conf_authmode(&config,require_peer?MBEDTLS_SSL_VERIFY_REQUIRED:MBEDTLS_SSL_VERIFY_NONE);
        mbedtls_ssl_conf_ca_chain(&config,&trust,nullptr);
        mbedtls_ssl_conf_min_tls_version(&config,MBEDTLS_SSL_VERSION_TLS1_2);
        mbedtls_ssl_conf_max_tls_version(&config,MBEDTLS_SSL_VERSION_TLS1_2);
#if defined(MBEDTLS_SSL_SESSION_TICKETS) && defined(MBEDTLS_SSL_CLI_C)
        if(role==MBEDTLS_SSL_IS_CLIENT)
            mbedtls_ssl_conf_session_tickets(&config,MBEDTLS_SSL_SESSION_TICKETS_DISABLED);
#endif
        if(!credential.empty()) {
            assert(mbedtls_x509_crt_parse_file(&cert,(credential+".pem").c_str())==0);
            assert(mbedtls_pk_parse_keyfile(&key,(credential+".key").c_str(),nullptr,
                mbedtls_ctr_drbg_random,&random)==0);
            assert(mbedtls_ssl_conf_own_cert(&config,&cert,&key)==0);
        }
        if (pin) mbedtls_ssl_conf_verify(&config,FixtureTlsPin::verify,pin);
        assert(mbedtls_ssl_setup(&ssl,&config)==0);
        if(hostname) assert(mbedtls_ssl_set_hostname(&ssl,hostname)==0);
        mbedtls_ssl_set_bio(&ssl,&wire,send,receive,nullptr);
    }
};
bool handshake(Endpoint& client,Endpoint& server) {
    bool a=false,b=false;
    for(unsigned i=0;i<128;++i) {
        for(auto entry:{std::pair<Endpoint*,bool*>{&client,&a},{&server,&b}}) {
            if(*entry.second) continue;
            const auto rc=mbedtls_ssl_handshake(&entry.first->ssl);
            if(!rc) *entry.second=true;
            else if(rc!=MBEDTLS_ERR_SSL_WANT_READ && rc!=MBEDTLS_ERR_SSL_WANT_WRITE)
                return false;
        }
        if(a && b) return true;
    }
    assert(false && "memory handshake did not converge");
    return false;
}
FixtureTlsPin::Digest fixture_digest(const std::string& file) {
    FixtureTlsPin::Digest digest{};
    std::ifstream f(file,std::ios::binary);
    f.read(reinterpret_cast<char*>(digest.data()),digest.size());
    assert(f.gcount()==static_cast<std::streamsize>(digest.size()));
    assert(f.peek()==std::char_traits<char>::eof());
    return digest;
}
void fixture_pin_scenario(const std::string& folder,const char* server_name,
                          const char* hostname,bool wrong_root,bool expect) {
    Pipe a,b;
    Wire cw{a,b},sw{b,a};
    auto root=fixture_digest(folder+"/fixture-ca.sha256");
    const auto leaf=fixture_digest(folder+"/server.sha256");
    if (wrong_root) root[0]^=1;
    FixtureTlsPin pin(root,leaf);
    Endpoint client,server;
    server.configure(MBEDTLS_SSL_IS_SERVER,folder+"/fixture-ca.pem",
                     folder+"/"+server_name,sw,nullptr);
    client.configure(MBEDTLS_SSL_IS_CLIENT,folder+"/fixture-ca.pem",
                     folder+"/reader",cw,hostname,&pin);
    constexpr TimeAuthority authority{1,1};
    TimeCheck now{authority,{static_cast<std::int64_t>(std::time(nullptr)),1000},true};
    QualifiedTime clock(authority);
    assert(clock.observe({authority,1,now.local,100,true},now));
    FixtureTlsHandshake driver(client.ssl,pin,clock,
        [](void*){return true;},[](void* p){return *static_cast<TimeCheck*>(p);},&now);
    auto state=FixtureHandshakeState::pending;
    bool server_done=false;
    for (unsigned i=0;i<128;++i) {
        if (state==FixtureHandshakeState::pending) state=driver.step();
        if (state==FixtureHandshakeState::denied) break;
        if (!server_done) {
            const int rc=mbedtls_ssl_handshake(&server.ssl);
            if (!rc) server_done=true;
            else assert(rc==MBEDTLS_ERR_SSL_WANT_READ || rc==MBEDTLS_ERR_SSL_WANT_WRITE);
        }
        if (server_done && state==FixtureHandshakeState::admitted) break;
    }
    assert(state==(expect?FixtureHandshakeState::admitted:FixtureHandshakeState::denied));
    if (expect) assert(server_done);
    assert(driver.step()==FixtureHandshakeState::denied);
    if (expect) {
        constexpr unsigned char payload[]{'Q','A'};
        unsigned char received[2]{};
        assert(mbedtls_ssl_write(&client.ssl,payload,2)==2);
        assert(mbedtls_ssl_read(&server.ssl,received,2)==2);
        assert(std::memcmp(payload,received,2)==0);
    }
}
void context_scenario(const std::string& folder,unsigned fault) {
    Pipe a,b;
    Wire cw{a,b},sw{b,a};
    std::ifstream file(folder+"/fixture-ca.der",std::ios::binary);
    std::vector<unsigned char> der((std::istreambuf_iterator<char>(file)),{});
    assert(!der.empty());
    auto root=fixture_digest(folder+"/fixture-ca.sha256");
    const auto leaf=fixture_digest(folder+"/server.sha256");
    constexpr TimeAuthority authority{1,1};
    TimeCheck now{authority,{static_cast<std::int64_t>(std::time(nullptr)),1000},true};
    QualifiedTime clock(authority);
    assert(clock.observe({authority,1,now.local,100,true},now));
    if (fault==1) root[0]^=1;
    if (fault==2) now.authorized=false;
    FixtureTlsContext client(root,leaf,clock,[](void*){return true;},
        [](void* p){return *static_cast<TimeCheck*>(p);},&now);
    Endpoint server;
    server.configure(MBEDTLS_SSL_IS_SERVER,folder+"/fixture-ca.pem",
        folder+(fault==3?"/alternate-server":"/server"),sw,nullptr,nullptr,false);
    const bool setup=client.setup(der.data(),der.size(),&cw,send,receive);
    assert(setup==(fault!=1 && fault!=2));
    assert(!client.setup(der.data(),der.size(),&cw,send,receive));
    auto state=FixtureHandshakeState::pending;
    for (unsigned i=0;i<128 && state==FixtureHandshakeState::pending;++i) {
        state=client.step();
        if (state!=FixtureHandshakeState::pending) break;
        const int rc=mbedtls_ssl_handshake(&server.ssl);
        assert(!rc || rc==MBEDTLS_ERR_SSL_WANT_READ || rc==MBEDTLS_ERR_SSL_WANT_WRITE);
        if (fault==4) now.authorized=false;
    }
    assert(state==(fault==0?FixtureHandshakeState::admitted:FixtureHandshakeState::denied));
    assert(client.step()==FixtureHandshakeState::denied);
    client.close();
    client.close();
}
ReaderPin pin_from(const std::string& folder) {
    ReaderPin pin{};
    pin.principal=3; pin.policy_revision=7;
    std::ifstream f(folder+"/reader.sha256",std::ios::binary);
    f.read(reinterpret_cast<char*>(pin.leaf.data()),pin.leaf.size());
    assert(f.gcount()==static_cast<std::streamsize>(pin.leaf.size()));
    assert(f.peek()==std::char_traits<char>::eof());
    return pin;
}
void scenario(const std::string& folder,const char* credential,const char* host,
              bool wrong_trust,bool expect_tls,bool expect_role) {
    Pipe a,b;
    Wire client_wire{a,b},server_wire{b,a};
    Endpoint client,server;
    server.configure(MBEDTLS_SSL_IS_SERVER,folder+"/fixture-ca.pem",
        folder+"/server",server_wire,nullptr);
    client.configure(MBEDTLS_SSL_IS_CLIENT,
        folder+(wrong_trust?"/other-ca.pem":"/fixture-ca.pem"),
        credential?folder+"/"+credential:"",client_wire,host);
    const bool completed=handshake(client,server);
    assert(completed==expect_tls);
    if(!completed) return;
    assert(mbedtls_ssl_get_verify_result(&client.ssl)==0);
    assert(mbedtls_ssl_get_verify_result(&server.ssl)==0);
    const auto pin=pin_from(folder);
    constexpr TimeAuthority authority{1,1};
    // Synthetic fixture authority; real system clock for X.509 verification.
    TimeCheck now{authority,{static_cast<std::int64_t>(std::time(nullptr)),1000},true};
    QualifiedTime clock(authority);
    assert(clock.observe({authority,1,now.local,100,true},now));
    constexpr TlsAdmission admitted{9,true,true,true,true};
    const auto role=mbedtls_reader(&server.ssl,admitted,pin,clock,now);
    assert(role.reader_role==expect_role && role.tls_verified==expect_role);
    if(expect_role) {
        assert(role.connection==9 && role.principal==3 && role.policy_revision==7);
        now.local.monotonic_ms+=QualifiedTime::max_age_ms;
        now.local.epoch+=QualifiedTime::max_age_ms/1000;
        assert(!mbedtls_reader(&server.ssl,admitted,pin,clock,now).reader_role);
        constexpr unsigned char payload[]{'o','k'};
        unsigned char received[sizeof(payload)]{};
        assert(mbedtls_ssl_write(&client.ssl,payload,sizeof(payload))==2);
        assert(mbedtls_ssl_read(&server.ssl,received,sizeof(received))==2);
        assert(std::memcmp(payload,received,sizeof(payload))==0);
    }
}
}
int main(int argc,char** argv) {
    assert(argc==2);
#if defined(MBEDTLS_PSA_CRYPTO_C)
    assert(psa_crypto_init()==PSA_SUCCESS);
#endif
    const std::string folder=argv[1];
    scenario(folder,"reader","powerwatch.invalid",false,true,true);
    scenario(folder,"unlisted","powerwatch.invalid",false,true,false);
    scenario(folder,nullptr,"powerwatch.invalid",false,false,false);
    scenario(folder,"untrusted","powerwatch.invalid",false,false,false);
    scenario(folder,"wrong","powerwatch.invalid",false,false,false);
    scenario(folder,"reader","wrong.invalid",false,false,false);
    scenario(folder,"reader","powerwatch.invalid",true,false,false);
    fixture_pin_scenario(folder,"server","powerwatch.invalid",false,true);
    fixture_pin_scenario(folder,"alternate-server","powerwatch.invalid",false,false);
    fixture_pin_scenario(folder,"server","wrong.invalid",false,false);
    fixture_pin_scenario(folder,"server","powerwatch.invalid",true,false);
    for (unsigned fault=0;fault<5;++fault) context_scenario(folder,fault);
    std::puts("Native QA fixture TLS context: PASS (5 cases, isolated trust and teardown)");
    std::puts("Native QA fixture TLS owner: PASS (4 handshakes, exact root/leaf, no fallback)");
    std::printf("Native mbedTLS %s: PASS (7 memory handshake cases, reader pin and expiry)\n",
                MBEDTLS_VERSION_STRING);
}
