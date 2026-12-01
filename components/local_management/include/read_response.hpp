#pragma once
#include "read_route.hpp"
#include "status_snapshot.hpp"

namespace powerwatch::management {
constexpr std::size_t read_body_capacity=4096;
constexpr std::size_t read_header_capacity=768;
struct ReadResponse {
    unsigned status=503;
    std::array<char,read_header_capacity> header{};
    std::size_t header_size=0;
    std::array<char,read_body_capacity> body{};
    std::size_t body_size=0;
};
// Offline HTTP/1.1 response preparation; no socket or auth implementation.
// Caller owns the output workspace and discards it on failure.
bool prepare_read_response(std::string_view method,std::string_view target,
    ReadAdmission gate,StatusSnapshot& snapshots,std::uint64_t now,ReadResponse& out);
}
