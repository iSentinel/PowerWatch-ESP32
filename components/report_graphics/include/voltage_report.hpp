#pragma once
#include "indexed_png.hpp"
#include <array>

namespace powerwatch::graphics {
constexpr unsigned report_width=720, report_height=480, report_max_samples=120;
constexpr unsigned report_colors=8;
constexpr std::size_t report_png_size=indexed_png_size(report_width,report_height,report_colors);
constexpr std::uint16_t missing_voltage=0xffff;
using VoltageSample=std::array<std::uint16_t,3>;
// Borrowed immutable, equally spaced samples in tenths of a volt.
// Missing is explicit, not zero. No timestamps or SD access here.
struct VoltageReport {
    const VoltageSample* samples=nullptr;
    std::size_t count=0;
};
bool valid_voltage_report(const VoltageReport& report);
bool render_voltage_row(void* report,unsigned y,std::uint8_t* pixels,std::size_t width);
bool voltage_report_png(const VoltageReport& report,ByteSink sink,void* context);
}
