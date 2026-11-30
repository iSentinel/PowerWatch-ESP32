#pragma once
#include <cstddef>

namespace powerwatch {
// WPA2/WPA3 passphrase only; open networks and raw PSK are not admitted.
constexpr bool wifi_credentials_valid(std::size_t ssid, std::size_t password) {
    return ssid >= 1 && ssid <= 32 && password >= 8 && password <= 63;
}
}
