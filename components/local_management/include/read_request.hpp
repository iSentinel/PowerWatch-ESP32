#pragma once
#include <cstddef>
#include <string_view>

namespace powerwatch::management {
constexpr std::size_t read_request_max=4096;
enum class RequestTarget { none, dashboard, status };
struct ReadRequest {
    RequestTarget target=RequestTarget::none;
};
// Complete frame only, no body or pipelining. Expected authority belongs
// to trusted listener configuration, not the request. No socket I/O.
bool parse_read_request(std::string_view frame,std::string_view authority,ReadRequest& out);
std::string_view request_path(ReadRequest request);
}
