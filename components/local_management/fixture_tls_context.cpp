#include "fixture_tls_context.hpp"
#include "mbedtls/sha256.h"

namespace powerwatch::management {
FixtureTlsContext::FixtureTlsContext(const Digest& root,const Digest& leaf,
    QualifiedTime& clock,FixtureTlsHandshake::Gate gate,
    FixtureTlsHandshake::Now now,void* context)
    :root_(root),clock_(clock),gate_(gate),now_(now),context_(context),
     bio_([](void* p){return static_cast<FixtureTlsContext*>(p)->live();},this),
     pin_(root,leaf),handshake_(ssl_,pin_,clock,gate,now,context) {
    mbedtls_entropy_init(&entropy_);
    mbedtls_ctr_drbg_init(&random_);
    mbedtls_x509_crt_init(&trust_);
    mbedtls_ssl_config_init(&config_);
    mbedtls_ssl_init(&ssl_);
}
FixtureTlsContext::~FixtureTlsContext() { close(); }
void FixtureTlsContext::close() {
    if (closed_) return;
    closed_=true;
    ready_=false;
    bio_.close();
    mbedtls_ssl_free(&ssl_);
    mbedtls_ssl_config_free(&config_);
    mbedtls_x509_crt_free(&trust_);
    mbedtls_ctr_drbg_free(&random_);
    mbedtls_entropy_free(&entropy_);
}
bool FixtureTlsContext::live() {
    return gate_ && now_ && gate_(context_) && clock_.trusted(now_(context_));
}
bool FixtureTlsContext::configure(const unsigned char* der,std::size_t size) {
    if (!der || !size || size>8192 || !live()) return false;
    Digest actual{};
    if (mbedtls_sha256(der,size,actual.data(),0) || actual!=root_) return false;
    if (mbedtls_x509_crt_parse_der(&trust_,der,size) || !live()) return false;
    if (trust_.raw.len!=size || trust_.next) return false;
    if (mbedtls_ctr_drbg_seed(&random_,mbedtls_entropy_func,&entropy_,nullptr,0) ||
        !live()) return false;
    if (mbedtls_ssl_config_defaults(&config_,MBEDTLS_SSL_IS_CLIENT,
            MBEDTLS_SSL_TRANSPORT_STREAM,MBEDTLS_SSL_PRESET_DEFAULT)) return false;
    mbedtls_ssl_conf_rng(&config_,mbedtls_ctr_drbg_random,&random_);
    mbedtls_ssl_conf_authmode(&config_,MBEDTLS_SSL_VERIFY_REQUIRED);
    mbedtls_ssl_conf_ca_chain(&config_,&trust_,nullptr);
    mbedtls_ssl_conf_min_tls_version(&config_,MBEDTLS_SSL_VERSION_TLS1_2);
    mbedtls_ssl_conf_max_tls_version(&config_,MBEDTLS_SSL_VERSION_TLS1_2);
#if defined(MBEDTLS_SSL_SESSION_TICKETS) && defined(MBEDTLS_SSL_CLI_C)
    mbedtls_ssl_conf_session_tickets(&config_,MBEDTLS_SSL_SESSION_TICKETS_DISABLED);
#endif
    mbedtls_ssl_conf_verify(&config_,FixtureTlsPin::verify,&pin_);
    return live() && !mbedtls_ssl_setup(&ssl_,&config_) &&
        !mbedtls_ssl_set_hostname(&ssl_,"powerwatch.invalid") && live();
}
bool FixtureTlsContext::setup(const unsigned char* der,std::size_t size,void* bio,
                              mbedtls_ssl_send_t* send,mbedtls_ssl_recv_t* receive) {
    if (attempted_ || closed_) return false;
    attempted_=true;
    if (!bio_.bind(bio,send,receive) || !configure(der,size)) {
        close();
        return false;
    }
    mbedtls_ssl_set_bio(&ssl_,&bio_,FixtureTlsBio::send,FixtureTlsBio::receive,nullptr);
    ready_=true;
    return true;
}
FixtureHandshakeState FixtureTlsContext::step() {
    if (!ready_ || closed_) return FixtureHandshakeState::denied;
    const auto result=handshake_.step();
    // This stage exposes no application I/O, so even success releases
    // the context immediately. No close-notify network call is attempted.
    if (result!=FixtureHandshakeState::pending) close();
    return result;
}
}
