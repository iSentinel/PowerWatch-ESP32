#pragma once
#include "voltage_report.hpp"
#include <string_view>

namespace powerwatch::graphics {
// Offline sendPhoto/editMessageMedia bodies only, no token, HTTP client or delivery authority.
inline constexpr std::string_view photo_content_type=
    "multipart/form-data; boundary=PowerWatch-V5-Report-7f3a4c9e";
// Zero message ID selects create; positive ID selects edit.
std::size_t photo_body_size(std::int64_t chat,std::int64_t message=0);
bool stream_photo_body(std::int64_t chat,const VoltageReport& report,
                       ByteSink sink,void* context,std::int64_t message=0);
}
