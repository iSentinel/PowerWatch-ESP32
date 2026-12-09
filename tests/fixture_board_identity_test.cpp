#include "fixture_board_identity.hpp"
#include "esp_chip_info.h"
#include "esp_mac.h"
#include <algorithm>
#include <cassert>
#include <cstdio>

using namespace powerwatch::management;
namespace {
esp_chip_model_t model=CHIP_ESP32S3;
std::array<unsigned char,6> mac{0x24,0x12,0x34,0x56,0x78,0x9a};
unsigned reads=0;
bool failure=false;
}
void esp_chip_info(esp_chip_info_t* out) { *out={model,0,0,2}; }
esp_err_t esp_efuse_mac_get_default(std::uint8_t* out) {
    ++reads;
    std::copy(mac.begin(),mac.end(),out);
    return failure?ESP_FAIL:ESP_OK;
}
int main() {
    FixtureBoardId first{},next{};
    assert(read_fixture_board_id(first));
    assert(first!=FixtureBoardId{} && reads==1);
    assert(read_fixture_board_id(next) && next==first && reads==2);
    constexpr FixtureBoardId expected{0x11,0xe2,0x20,0x11,0xe9,0x57,0x64,0xe7,
        0x06,0xf1,0x5a,0x6c,0x3b,0x21,0x14,0x0d};
    assert(first==expected);
    ++mac[5];
    assert(read_fixture_board_id(next) && next!=first);
    model=CHIP_ESP32;
    const auto before=reads;
    assert(!read_fixture_board_id(next) && next==FixtureBoardId{} && reads==before);
    model=CHIP_ESP32S3;
    failure=true;
    next=first;
    assert(!read_fixture_board_id(next) && next==FixtureBoardId{});
    failure=false;
    for (unsigned fault=0;fault<4;++fault) {
        mac={0x24,0x12,0x34,0x56,0x78,0x9a};
        if (fault==0) mac.fill(0);
        if (fault==1) mac.fill(0xff);
        if (fault==2) mac[0]|=1;
        if (fault==3) mac[0]|=2;
        next=first;
        assert(!read_fixture_board_id(next) && next==FixtureBoardId{});
    }
    std::puts("TLS factory board identity: PASS (stable, chip, MAC, SDK faults)");
}
