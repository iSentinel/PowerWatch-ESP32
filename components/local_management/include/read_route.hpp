#pragma once
#include "status_html.hpp"
#include "status_json.hpp"

namespace powerwatch::management {
// Pure route policy. These booleans must be supplied by an independently
// qualified listener/authentication owner, not by request parameters.
struct ReadAdmission {
    bool enabled=false,local_peer=false,secure_transport=false,authenticated=false;
};
enum class ReadPage { none, dashboard, status };
struct ReadPlan {
    unsigned status=503;
    ReadPage page=ReadPage::none;
    std::string_view type{};
};
ReadPlan read_route(std::string_view method,std::string_view target,ReadAdmission gate);
// Offline body generation; admission is checked again. No HTTP socket.
bool read_body(std::string_view method,std::string_view target,ReadAdmission gate,
               const DeviceStatus& status,HtmlSink sink,void* context);
}
