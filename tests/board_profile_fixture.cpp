#include "board.hpp"
#include <array>
#include <cstdio>

using namespace powerwatch::board;
namespace {
constexpr std::array<int,13> pins{lcd_sck,lcd_mosi,lcd_cs,lcd_dc,lcd_reset,
    lcd_backlight,boot_button,sd_clk,sd_cmd,sd_d0,sd_d1,sd_d2,sd_d3};
constexpr bool pins_unique() {
    for(std::size_t i=0;i<pins.size();++i) {
        if(pins[i]<0 || pins[i]>48) return false;
        for(std::size_t j=0;j<i;++j) if(pins[i]==pins[j]) return false;
    }
    return true;
}
static_assert(pins_unique());
static_assert(boot_button==0);
static_assert(lcd_width>0 && lcd_height>0);
}
int main() {
    std::printf("%s %u %u %d %d\n",name,flash_bytes,psram_bytes,lcd_width,lcd_height);
    for(int pin:pins) std::printf("%d ",pin);
    std::puts("");
}
