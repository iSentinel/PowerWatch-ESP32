#pragma once
#include "monitor_raster.hpp"
#include <algorithm>
#include <string_view>

namespace powerwatch::geek::detail {
using Glyph = std::array<std::uint8_t,7>;
constexpr std::uint16_t bg=0x0841, panel=0x18e3, white=0xffff,
    muted=0x9cf3, green=0x47e8, amber=0xfd20, red=0xf986;

inline Glyph glyph(char32_t c) {
    switch (c) {
    case '0': return {14,17,19,21,25,17,14};
    case '1': return {4,12,4,4,4,4,14};
    case '2': return {14,17,1,2,4,8,31};
    case '3': return {30,1,1,14,1,1,30};
    case '4': return {2,6,10,18,31,2,2};
    case '5': return {31,16,16,30,1,1,30};
    case '6': return {14,16,16,30,17,17,14};
    case '7': return {31,1,2,4,8,8,8};
    case '8': return {14,17,17,14,17,17,14};
    case '9': return {14,17,17,15,1,1,14};
    case 'A': return {14,17,17,31,17,17,17};
    case 'D': return {30,17,17,17,17,17,30};
    case 'E': return {31,16,16,30,16,16,31};
    case 'F': return {31,16,16,30,16,16,16};
    case 'G': return {14,17,16,23,17,17,14};
    case 'I': return {14,4,4,4,4,4,14};
    case 'K': return {17,18,20,24,20,18,17};
    case 'L': return {16,16,16,16,16,16,31};
    case 'N': return {17,25,21,19,17,17,17};
    case 'O': return {14,17,17,17,17,17,14};
    case 'P': return {30,17,17,30,16,16,16};
    case 'R': return {30,17,17,30,20,18,17};
    case 'T': return {31,4,4,4,4,4,4};
    case 'U': return {17,17,17,17,17,17,14};
    case 'V': return {17,17,17,17,17,10,4};
    case 'W': return {17,17,17,21,21,21,10};
    case U'А': return glyph('A');
    case U'В': return {30,17,17,30,17,17,30};
    case U'Г': return {31,16,16,16,16,16,16};
    case U'Д': return {14,10,10,10,17,31,17};
    case U'Е': return glyph('E');
    case U'Є': return {14,17,16,30,16,17,14};
    case U'І': return glyph('I');
    case U'Й': return {10,4,17,19,21,25,17};
    case U'К': return glyph('K');
    case U'Л': return {7,9,9,9,9,9,17};
    case U'М': return {17,27,21,21,17,17,17};
    case U'Н': return {17,17,17,31,17,17,17};
    case U'О': return glyph('O');
    case U'П': return {31,17,17,17,17,17,17};
    case U'Р': return glyph('P');
    case U'С': return {14,17,16,16,16,17,14};
    case U'Т': return glyph('T');
    case U'У': return {17,17,17,15,1,17,14};
    case U'Ч': return {17,17,17,15,1,1,1};
    case 'Y': return {17,17,10,4,4,4,4};
    case 'S': return {14,17,16,14,1,17,14};
    case U'З': return {14,17,1,6,1,17,14};
    case U'И': return {17,17,19,21,25,17,17};
    case U'Ф': return {4,14,21,21,14,4,4};
    case U'Ю': return {18,21,21,29,21,21,18};
    case U'Я': return {15,17,17,15,5,9,17};
    case U'Ш': return {21,21,21,21,21,21,31};
    case U'Ц': return {17,17,17,17,17,31,1};
    case U'Ь': return {16,16,16,30,17,17,30};
    case U'Х': return {17,17,10,4,10,17,17};
    case U'Ж': return {21,21,14,4,14,21,21};
    case '+': return {0,4,4,31,4,4,0};
    case ':': return {0,12,12,0,12,12,0};
    case '-': return {0,0,0,31,0,0,0};
    case '.': return {0,0,0,0,0,12,12};
    default: return {};
    }
}
struct Band {
    int y, rows;
    std::uint16_t* pixels;
    void rect(int x,int top,int width,int height,std::uint16_t color) {
        const int left=std::max(0,x), right=std::min(monitor_width,x+width);
        for(int r=std::max(top,y);r<std::min(top+height,y+rows);++r)
            if(left<right) std::fill(pixels+(r-y)*monitor_width+left,
                                     pixels+(r-y)*monitor_width+right,color);
    }
    template<class Text>
    void text(int x,int top,Text value,int scale,std::uint16_t color) {
        for(auto c:value) {
            auto bits=glyph(c);
            for(int r=0;r<7;++r)
                for(int col=0;col<5;++col)
                    if(bits[r] & (1U << (4-col)))
                        rect(x+col*scale,top+r*scale,scale,scale,color);
            x+=6*scale;
        }
    }
};

inline bool valid_band(int y,int rows,const std::uint16_t* pixels,std::size_t capacity) {
    return pixels && y>=0 && y<monitor_height && rows>0 &&
        rows<=monitor_band_rows && rows<=monitor_height-y &&
        capacity>=static_cast<std::size_t>(rows*monitor_width);
}
}
