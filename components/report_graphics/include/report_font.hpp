#pragma once
#include <array>
#include <cstdint>

namespace powerwatch::graphics {
using ReportGlyph=std::array<std::uint8_t,7>;
// Original compact uppercase display glyphs, restricted report vocabulary.
ReportGlyph report_glyph(char32_t c);
}
