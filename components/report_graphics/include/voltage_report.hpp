#pragma once
#include "indexed_png.hpp"
#include <array>

namespace powerwatch::graphics {
constexpr unsigned report_width=720, report_height=480, report_max_samples=120;
constexpr unsigned report_colors=8;
constexpr std::size_t report_png_size=indexed_png_size(report_width,report_height,report_colors);
constexpr std::uint16_t missing_voltage=0xffff;
using VoltageSample=std::array<std::uint16_t,3>;
constexpr std::uint32_t report_max_duration_s=7*24*3600;
// Borrowed immutable samples in tenths of a volt. Optional strictly
// increasing elapsed seconds starting at zero; no absolute clock claim.
// Without offsets the original equally spaced ordinal view is used.
struct VoltageReport {
    const VoltageSample* samples=nullptr;
    std::size_t count=0;
    const std::uint32_t* elapsed_s=nullptr;
    std::uint32_t max_gap_s=0;
    // Voltage scale in tenths of a volt. A value outside is drawn at its edge.
    std::uint16_t low=0,high=4000;
    // Clock time under the chart, only without elapsed_s: minutes from
    // midnight to the first sample (-1: no clock) and between two samples.
    int start_minute=-1;
    int point_minutes=0;
};
bool valid_voltage_report(const VoltageReport& report);
bool render_voltage_row(void* report,unsigned y,std::uint8_t* pixels,std::size_t width);
bool voltage_report_png(const VoltageReport& report,ByteSink sink,void* context);
}
