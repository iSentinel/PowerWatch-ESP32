#include "shelly_decode.hpp"
#include "cJSON.h"
#include <cmath>
#include <cstring>
#include <memory>

namespace powerwatch {
namespace {
constexpr std::size_t body_limit = 4096;
constexpr unsigned nesting_limit = 8;

// Bound parser recursion and reject embedded NUL (including escaped NUL).
bool admissible(std::string_view body) {
    if (body.empty() || body.size() > body_limit ||
        body.find('\0') != body.npos || body.find("\\u0000") != body.npos)
        return false;
    unsigned depth = 0;
    bool quoted = false, escaped = false;
    for (char c : body) {
        if (quoted) {
            if (escaped) escaped = false;
            else if (c == '\\') escaped = true;
            else if (c == '"') quoted = false;
        } else if (c == '"') quoted = true;
        else if (c == '{' || c == '[') {
            if (++depth > nesting_limit) return false;
        } else if (c == '}' || c == ']') {
            if (!depth) return false;
            --depth;
        }
    }
    return !quoted && depth == 0;
}

bool unique_keys(const cJSON* root) {
    for (auto* a = root->child; a; a = a->next) {
        if (!a->string) return false;
        for (auto* b = a->next; b; b = b->next)
            if (!b->string || std::strcmp(a->string, b->string) == 0) return false;
    }
    return true;
}

bool no_errors(const cJSON* root, const char* key) {
    const auto* value = cJSON_GetObjectItemCaseSensitive(root, key);
    return !value || (cJSON_IsArray(value) && cJSON_GetArraySize(value) == 0);
}

Phase read_phase(const cJSON* root, const char* key, const char* errors) {
    const auto* value = cJSON_GetObjectItemCaseSensitive(root, key);
    if (!cJSON_IsNumber(value) || !no_errors(root, errors)) return {};
    const auto voltage = value->valuedouble;
    // Conservative development envelope, not a voltage alarm threshold.
    if (!std::isfinite(voltage) || voltage < 0 || voltage > 400) return {};
    return {static_cast<float>(voltage), true};
}
}

ShellyReading decode_em_status(std::string_view body, std::uint64_t now_ms) {
    ShellyReading out{};
    if (!admissible(body)) return out;
    const char* end = nullptr;
    std::unique_ptr<cJSON, decltype(&cJSON_Delete)> root(
        cJSON_ParseWithLengthOpts(body.data(), body.size(), &end, false), cJSON_Delete);
    if (!root || !cJSON_IsObject(root.get()) || !end ||
        !unique_keys(root.get())) return out;
    while (end < body.data() + body.size() &&
           (*end == ' ' || *end == '\n' || *end == '\r' || *end == '\t')) ++end;
    if (end != body.data() + body.size()) return out;
    const auto* id = cJSON_GetObjectItemCaseSensitive(root.get(), "id");
    if (!cJSON_IsNumber(id) || id->valuedouble != 0 ||
        cJSON_GetObjectItemCaseSensitive(root.get(), "error")) return out;
    if (!no_errors(root.get(), "errors")) {
        out.result = ShellyDecode::component_error;
        return out;
    }
    out.observation = {{{read_phase(root.get(), "a_voltage", "a_errors"),
                         read_phase(root.get(), "b_voltage", "b_errors"),
                         read_phase(root.get(), "c_voltage", "c_errors")}},
                       now_ms, true};
    out.result = ShellyDecode::ok;
    return out;
}
}
