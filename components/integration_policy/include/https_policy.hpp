#pragma once

#include <cstddef>
#include <string_view>

namespace powerwatch {

// Narrow ASCII HTTPS endpoint policy. Reject userinfo, fragments, explicit
// ports and non-DNS hosts; never log the URL (path/query may contain a secret).
constexpr bool https_endpoint_valid(std::string_view url) {
    constexpr std::string_view prefix = "https://";
    if (url.size() <= prefix.size() || url.size() > 512 ||
        url.substr(0, prefix.size()) != prefix) return false;
    for (const unsigned char c : url) {
        if (c <= 0x20 || c >= 0x7f || c == '#' || c == '\\') return false;
    }
    auto rest = url.substr(prefix.size());
    auto host = rest.substr(0, rest.find_first_of("/?"));
    if (host.empty() || host.size() > 253 || host.find('.') == host.npos)
        return false;
    bool has_letter = false;
    std::size_t label_size = 0;
    char previous = 0;
    for (const char c : host) {
        const bool letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
        const bool digit = c >= '0' && c <= '9';
        if (c == '.') {
            if (!label_size || previous == '-') return false;
            label_size = 0;
        } else {
            if (!(letter || digit || c == '-') ||
                (!label_size && c == '-') || ++label_size > 63) return false;
            has_letter = has_letter || letter;
        }
        previous = c;
    }
    if (!has_letter || !label_size || previous == '-') return false;
    // Require an alphabetic final DNS label (not a numeric/hex IP alias).
    const auto tld = host.substr(host.rfind('.') + 1);
    if (tld.size() < 2) return false;
    for (const char c : tld) {
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')))
            return false;
    }
    return true;
}

enum class HttpOutcome { success, retry, rate_limit, reject };
constexpr HttpOutcome http_outcome(int status) {
    if (status >= 200 && status < 300) return HttpOutcome::success;
    if (status == 429) return HttpOutcome::rate_limit;
    if (status == 408 || (status >= 500 && status < 600))
        return HttpOutcome::retry;
    return HttpOutcome::reject;
}

// Tracks a bounded response; no unbounded body allocation.
class ResponseBudget {
public:
    static constexpr std::size_t maximum = 8192;
    bool accept(std::size_t bytes) {
        if (failed_ || bytes > maximum - used_) {
            failed_ = true;
            return false;
        }
        used_ += bytes;
        return true;
    }
    std::size_t used() const { return used_; }
    bool failed() const { return failed_; }
private:
    std::size_t used_ = 0;
    bool failed_ = false;
};

}
