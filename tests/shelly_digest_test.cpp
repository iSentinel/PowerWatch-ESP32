#include "shelly_digest.hpp"
#include <cassert>
#include <cstdio>
#include <string_view>

extern "C" unsigned char* SHA256(const unsigned char*, std::size_t, unsigned char*);
using namespace powerwatch;
bool hash(std::string_view text, DigestHex& out) {
    unsigned char bytes[32]{};
    if (!SHA256(reinterpret_cast<const unsigned char*>(text.data()), text.size(), bytes)) return false;
    for (unsigned i=0; i<32; ++i) std::snprintf(out.data()+2*i, 3, "%02x", bytes[i]);
    return true;
}
int main() {
    constexpr auto realm = "shellypro3em-fixture";
    constexpr auto good = "Digest qop=\"auth\", realm=\"shellypro3em-fixture\", nonce=\"abc123+/=\", algorithm=SHA-256";
    DigestChallenge c{};
    assert(parse_digest(good, realm, c));
    DigestHeader h{};
    assert(make_digest(c, "fixture-pass", "0123456789abcdef0123456789abcdef", hash, h));
    assert(std::string_view(h.data()).find("response=\"015d530183ad5312bf541aefbe2d7d2192bdcd6cc9a246e9be798a14f3339e3a\"") != std::string_view::npos);
    assert(std::string_view(h.data()).find("fixture-pass") == std::string_view::npos);
    assert(!parse_digest(good, "wrong-realm", c));
    for (auto bad : {"Basic realm=\"shellypro3em-fixture\"",
         "Digest realm=\"shellypro3em-fixture\", nonce=\"abc\", algorithm=MD5, qop=auth",
         "Digest realm=\"shellypro3em-fixture\", nonce=\"abc\", algorithm=SHA-256, qop=auth-int",
         "Digest realm=\"shellypro3em-fixture\", nonce=\"abc\", algorithm=SHA-256, qop=auth, qop=auth",
         "Digest realm=\"shellypro3em-fixture\", nonce=\"abc\", algorithm=SHA-256, qop=auth,",
         "Digest realm=\"shellypro3em-fixture\", nonce=\"abc\\xyz\", algorithm=SHA-256, qop=auth"})
        assert(!parse_digest(bad, realm, c));
    assert(parse_digest(good, realm, c));
    assert(!make_digest(c, "", "0123456789abcdef0123456789abcdef", hash, h));
    assert(h[0] == 0);
    assert(!make_digest(c, "fixture-pass", "bad", hash, h));
    assert(!make_digest(c, "fixture-pass", "0123456789abcdef0123456789abcdef", hash, h, 0));
    assert(make_digest(c, "fixture-pass", "0123456789abcdef0123456789abcdef", hash, h, 0x2a));
    assert(std::string_view(h.data()).find("nc=0000002a") != std::string_view::npos);
    assert(std::string_view(h.data()).find("015d530183ad5312bf541aefbe2d7d2192bdcd6cc9a246e9be798a14f3339e3a") == std::string_view::npos);
    std::puts("Shelly SHA-256 Digest: PASS (independent SHA256 vector and rejection cases)");
}
