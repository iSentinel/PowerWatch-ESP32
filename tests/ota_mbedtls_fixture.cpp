#include "mbedtls/pk.h"
#include "mbedtls/sha256.h"
#include "mbedtls/version.h"
#include "psa/crypto.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace {
using Bytes=std::vector<unsigned char>;
Bytes read(const std::string& path) {
    std::ifstream file(path,std::ios::binary);
    assert(file);
    return Bytes(std::istreambuf_iterator<char>(file),{});
}
bool verify(const Bytes& key,const Bytes& message,const Bytes& signature) {
    mbedtls_pk_context pk;
    mbedtls_pk_init(&pk);
    std::array<unsigned char,32> hash{};
    const bool ok=mbedtls_sha256(message.data(),message.size(),hash.data(),0)==0 &&
        mbedtls_pk_parse_public_key(&pk,key.data(),key.size())==0 &&
        mbedtls_pk_can_do(&pk,MBEDTLS_PK_ECDSA) &&
        mbedtls_pk_get_bitlen(&pk)==256 &&
        mbedtls_pk_verify(&pk,MBEDTLS_MD_SHA256,hash.data(),hash.size(),
                          signature.data(),signature.size())==0;
    mbedtls_pk_free(&pk);
    return ok;
}
void ed25519_capability() {
    // RFC 8032 section 7.1 TEST 1 public key, no private key material.
    constexpr std::array<unsigned char,32> public_key{
        0xd7,0x5a,0x98,0x01,0x82,0xb1,0x0a,0xb7,0xd5,0x4b,0xfe,0xd3,0xc9,0x64,0x07,0x3a,
        0x0e,0xe1,0x72,0xf3,0xda,0xa6,0x23,0x25,0xaf,0x02,0x1a,0x68,0xf7,0x07,0x51,0x1a};
    psa_key_attributes_t attr=PSA_KEY_ATTRIBUTES_INIT;
    psa_set_key_type(&attr,PSA_KEY_TYPE_ECC_PUBLIC_KEY(PSA_ECC_FAMILY_TWISTED_EDWARDS));
    psa_set_key_bits(&attr,255);
    psa_set_key_usage_flags(&attr,PSA_KEY_USAGE_VERIFY_MESSAGE);
    psa_set_key_algorithm(&attr,PSA_ALG_PURE_EDDSA);
    mbedtls_svc_key_id_t key=MBEDTLS_SVC_KEY_ID_INIT;
    const auto result=psa_import_key(&attr,public_key.data(),public_key.size(),&key);
    psa_reset_key_attributes(&attr);
    std::printf("Ed25519 native PSA import status=%ld\n",static_cast<long>(result));
    if(result==PSA_SUCCESS) assert(psa_destroy_key(key)==PSA_SUCCESS);
    // An imported key alone is not evidence of signature verification.
    // This checkpoint deliberately does not qualify Ed25519 as supported.
}
}
int main(int argc,char** argv) {
    assert(argc==2);
    assert(psa_crypto_init()==PSA_SUCCESS);
    const std::string root=argv[1];
    const auto key=read(root+"/p256.der"), other=read(root+"/other.der");
    const auto message=read(root+"/message"), sig=read(root+"/signature");
    assert(key.size()==91 && other.size()==91 && !message.empty());
    assert(!sig.empty() && sig.size()<=72);
    assert(verify(key,message,sig));
    assert(!verify(other,message,sig));
    auto changed=message; changed.back()^=1;
    assert(!verify(key,changed,sig));
    changed=sig; changed.back()^=1;
    assert(!verify(key,message,changed));
    changed=sig; changed.push_back(0);
    assert(!verify(key,message,changed));
    changed=sig; changed.pop_back();
    assert(!verify(key,message,changed));
    changed=key; changed[0]^=1;
    assert(!verify(changed,message,sig));
    ed25519_capability();
    std::printf("Native mbedTLS %s: P-256 SHA256 interoperability PASS (7 cases)\n",
                MBEDTLS_VERSION_STRING);
}
