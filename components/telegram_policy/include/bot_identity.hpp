#pragma once
#include <cstdint>
#include <string_view>

namespace powerwatch {
constexpr std::uint64_t bot_id_max=4503599627370495ULL;
// Token prefix is a configured identity hint, not a verified getMe result.
inline std::uint64_t bot_token_id(std::string_view token) {
    const auto colon=token.find(':');
    if (token.size()>128 || colon==token.npos || !colon || colon>16 ||
        token.front()=='0' || colon+1==token.size()) return 0;
    std::uint64_t id=0;
    for (std::size_t i=0;i<colon;++i) {
        if (token[i]<'0'||token[i]>'9') return 0;
        id=id*10+static_cast<unsigned>(token[i]-'0');
        if (id>bot_id_max) return 0;
    }
    for (std::size_t i=colon+1;i<token.size();++i) {
        const char c=token[i];
        if (!((c>='A'&&c<='Z')||(c>='a'&&c<='z')||
              (c>='0'&&c<='9')||c=='-'||c=='_')) return 0;
    }
    return id;
}
}
