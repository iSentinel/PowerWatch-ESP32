#include "shelly_digest.hpp"
#include "secure_wipe.hpp"
#include <cstdio>
#include <cstring>

namespace powerwatch {
namespace {
bool token(std::string_view s, std::size_t limit) {
    if (s.empty() || s.size() > limit) return false;
    for (char c : s)
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
              (c >= '0' && c <= '9') || c == '-' || c == '_' ||
              c == '+' || c == '/' || c == '=' || c == '.')) return false;
    return true;
}
void trim(std::string_view& s) {
    while (!s.empty() && (s.front() == ' ' || s.front() == '\t')) s.remove_prefix(1);
    while (!s.empty() && (s.back() == ' ' || s.back() == '\t')) s.remove_suffix(1);
}
bool next(std::string_view& s, std::string_view& key, std::string_view& value) {
    trim(s);
    const auto eq = s.find('=');
    if (eq == s.npos) return false;
    key = s.substr(0, eq); trim(key); s.remove_prefix(eq + 1); trim(s);
    if (s.empty()) return false;
    if (s.front() == '"') {
        s.remove_prefix(1);
        const auto end = s.find('"');
        if (end == s.npos) return false;
        value = s.substr(0, end);
        s.remove_prefix(end + 1); trim(s);
    } else {
        const auto end = s.find(',');
        value = s.substr(0, end); trim(value);
        s.remove_prefix(end == s.npos ? s.size() : end);
    }
    if (s.empty()) return true;
    if (s.front() != ',') return false;
    s.remove_prefix(1); trim(s);
    return !s.empty();
}
template<std::size_t N>
bool hash_text(char (&buf)[N], int n, Sha256 hash, DigestHex& out) {
    const bool good = n >= 0 && static_cast<std::size_t>(n) < N &&
                      hash({buf, static_cast<std::size_t>(n)}, out);
    wipe_digest(buf, N);
    return good;
}
}

void wipe_digest(void* data, std::size_t size) {
    secure_wipe(data, size);
}

bool parse_digest(std::string_view s, std::string_view realm, DigestChallenge& out) {
    out = {};
    if (s.size() > 512 || s.substr(0, 7) != "Digest " || !token(realm, 96)) return false;
    s.remove_prefix(7);
    unsigned seen = 0;
    DigestChallenge parsed{};
    while (!s.empty()) {
        std::string_view k, v;
        if (!next(s, k, v)) return false;
        unsigned bit = 0;
        if (k == "realm" && v == realm) { bit = 1; parsed.realm = v; }
        else if (k == "nonce" && token(v, 160)) { bit = 2; parsed.nonce = v; }
        else if (k == "algorithm" && v == "SHA-256") bit = 4;
        else if (k == "qop" && v == "auth") bit = 8;
        else if (k == "opaque" && token(v, 96)) { bit = 16; parsed.opaque = v; }
        else return false;
        if (seen & bit) return false;
        seen |= bit;
    }
    if ((seen & 15) != 15) return false;
    out = parsed;
    return true;
}

bool make_digest(const DigestChallenge& c, std::string_view password,
                 std::string_view cnonce, Sha256 hash, DigestHeader& out,
                 std::uint32_t nc) {
    out.fill(0);
    if (!hash || nc == 0 || !token(c.realm, 96) || !token(c.nonce, 160) ||
        (!c.opaque.empty() && !token(c.opaque, 96)) ||
        password.empty() || password.size() > 128 || cnonce.size() != 32 ||
        password.find('\0') != password.npos) return false;
    for (char x : cnonce) if (!((x >= '0' && x <= '9') || (x >= 'a' && x <= 'f'))) return false;
    char buf[512]{};
    DigestHex a{}, b{}, response{};
    bool ok = hash_text(buf, std::snprintf(buf, sizeof(buf), "admin:%.*s:%.*s",
        static_cast<int>(c.realm.size()), c.realm.data(),
        static_cast<int>(password.size()), password.data()), hash, a);
    if (ok) ok = hash("GET:/rpc/EM.GetStatus?id=0", b);
    if (ok) ok = hash_text(buf, std::snprintf(buf, sizeof(buf),
        "%s:%.*s:%08lx:%.*s:auth:%s", a.data(),
        static_cast<int>(c.nonce.size()), c.nonce.data(), static_cast<unsigned long>(nc),
        static_cast<int>(cnonce.size()), cnonce.data(), b.data()), hash, response);
    if (ok) {
        const auto n = std::snprintf(out.data(), out.size(),
            "Digest username=\"admin\", realm=\"%.*s\", nonce=\"%.*s\", uri=\"%s\", algorithm=SHA-256, response=\"%s\", qop=auth, nc=%08lx, cnonce=\"%.*s\"",
            static_cast<int>(c.realm.size()), c.realm.data(),
            static_cast<int>(c.nonce.size()), c.nonce.data(), shelly_uri,
            response.data(), static_cast<unsigned long>(nc),
            static_cast<int>(cnonce.size()), cnonce.data());
        ok = n > 0 && static_cast<std::size_t>(n) < out.size();
        if (ok && !c.opaque.empty()) {
            const auto tail = std::snprintf(out.data()+n, out.size()-n,
                ", opaque=\"%.*s\"", static_cast<int>(c.opaque.size()), c.opaque.data());
            ok = tail > 0 && static_cast<std::size_t>(tail) < out.size()-n;
        }
    }
    wipe_digest(a.data(), a.size()); wipe_digest(b.data(), b.size());
    wipe_digest(response.data(), response.size());
    if (!ok) wipe_digest(out.data(), out.size());
    return ok;
}
}
