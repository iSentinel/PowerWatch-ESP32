#pragma once
#include "device_status.hpp"
#include <string_view>

namespace powerwatch::management {
// Offline, synchronous HTML streaming. No external resources, scripts,
// credentials or listener. Failed streams must be discarded by caller.
using HtmlSink=bool (*)(void*,std::string_view);
bool status_html(const DeviceStatus& status,HtmlSink sink,void* context);
}
