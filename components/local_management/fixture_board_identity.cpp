#include "fixture_board_identity.hpp"
#include "esp_chip_info.h"
#include "esp_mac.h"
#include "mbedtls/sha256.h"
#include <algorithm>

namespace powerwatch::management {
bool read_fixture_board_id(FixtureBoardId& out) {
    out={};
    esp_chip_info_t chip{};
    esp_chip_info(&chip);
    if (chip.model!=CHIP_ESP32S3) return false;
    constexpr char domain[]="PowerWatch TLS fixture ESP32-S3 board v1";
    std::array<unsigned char,sizeof(domain)+6> message{};
    std::copy_n(domain,sizeof(domain),message.begin());
    auto* mac=message.data()+sizeof(domain);
    if (esp_efuse_mac_get_default(mac)!=ESP_OK || (mac[0]&3U) ||
        std::all_of(mac,mac+6,[](auto byte){return byte==0;})) return false;
    std::array<unsigned char,32> hash{};
    if (mbedtls_sha256(message.data(),message.size(),hash.data(),0)) return false;
    std::copy_n(hash.begin(),out.size(),out.begin());
    return true;
}
}
