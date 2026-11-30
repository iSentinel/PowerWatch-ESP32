#include "https_policy.hpp"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace powerwatch;

int main() {
    assert(https_endpoint_valid("https://hc-ping.com/example"));
    assert(https_endpoint_valid("https://example.org/ping?key=example"));
    assert(https_endpoint_valid("https://api.example.org"));
    assert(!https_endpoint_valid("http://example.org"));
    assert(!https_endpoint_valid("https://"));
    assert(!https_endpoint_valid("https://localhost"));
    assert(!https_endpoint_valid("https://127.0.0.1/a"));
    assert(!https_endpoint_valid("https://0x7f.0.0.0x1/a"));
    assert(!https_endpoint_valid("https://example.123"));
    assert(!https_endpoint_valid("https://example.x"));
    assert(!https_endpoint_valid("https://user@example.org"));
    assert(!https_endpoint_valid("https://example.org:8443/a"));
    assert(!https_endpoint_valid("https://example.org#fragment"));
    assert(!https_endpoint_valid("https://example.org/a b"));
    assert(!https_endpoint_valid("https://example.org/a\\b"));
    assert(!https_endpoint_valid("https://-example.org"));
    assert(!https_endpoint_valid("https://example-.org"));
    assert(!https_endpoint_valid("https://example..org"));
    assert(!https_endpoint_valid("https://example.org."));
    assert(!https_endpoint_valid("https://example%2eorg"));
    assert(http_outcome(200) == HttpOutcome::success);
    assert(http_outcome(204) == HttpOutcome::success);
    assert(http_outcome(302) == HttpOutcome::reject);
    assert(http_outcome(401) == HttpOutcome::reject);
    assert(http_outcome(408) == HttpOutcome::retry);
    assert(http_outcome(429) == HttpOutcome::rate_limit);
    assert(http_outcome(503) == HttpOutcome::retry);
    ResponseBudget b;
    assert(b.accept(4096));
    assert(b.accept(4096));
    assert(b.used() == ResponseBudget::maximum);
    assert(!b.accept(1));
    assert(b.failed());
    assert(!b.accept(0));
    ResponseBudget overflow;
    assert(!overflow.accept(std::numeric_limits<std::size_t>::max()));
    assert(overflow.used() == 0);
    std::puts("HTTPS policy: PASS (endpoint, response classification, bounded body)");
}
