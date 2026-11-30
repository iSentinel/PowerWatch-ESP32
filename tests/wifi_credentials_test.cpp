#include "wifi_credentials.hpp"
#include <cassert>
#include <cstdio>

int main() {
    using powerwatch::wifi_credentials_valid;
    assert(!wifi_credentials_valid(0, 8));
    assert(wifi_credentials_valid(1, 8));
    assert(wifi_credentials_valid(32, 63));
    assert(!wifi_credentials_valid(33, 8));
    assert(!wifi_credentials_valid(12, 7));
    assert(!wifi_credentials_valid(12, 64));
    assert(!wifi_credentials_valid(12, 0));
    std::puts("Wi-Fi credentials policy: PASS (7 assertions)");
}
