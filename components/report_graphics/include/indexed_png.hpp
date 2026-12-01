#pragma once
#include <cstddef>
#include <cstdint>

namespace powerwatch::graphics {
constexpr unsigned png_max_width=800, png_max_height=600;
struct Rgb { std::uint8_t r,g,b; };
using RowSource=bool (*)(void*,unsigned,std::uint8_t*,std::size_t);
using ByteSink=bool (*)(void*,const std::uint8_t*,std::size_t);
// Four-bit palette PNG, stored DEFLATE, filter 0. No heap or full frame.
// A false result leaves a possibly partial stream: caller must discard it.
bool indexed_png(unsigned width,unsigned height,const Rgb* palette,
                 unsigned colors,RowSource row,void* row_ctx,
                 ByteSink sink,void* sink_ctx);
}
