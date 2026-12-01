#pragma once
#include "request_frame.hpp"
#include "read_response.hpp"

namespace powerwatch::management {
// One connection owner and one publisher mailbox; no TLS memory included.
// RequestFrame is single-use and must not be reused for another connection.
struct ManagementWorkspace {
    RequestFrame request;
    ReadResponse response;
    StatusSnapshot snapshots;
};
constexpr std::size_t management_workspace_limit=10240;
static_assert(sizeof(ManagementWorkspace)<=management_workspace_limit,
              "Local management workspace exceeds static budget");
}
