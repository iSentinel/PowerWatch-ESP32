#pragma once
#include <array>
#include <cstdint>

namespace powerwatch::management {
using FixtureBoardId=std::array<unsigned char,16>;
// Read factory MAC on ESP32-S3 only, domain-hash and truncate to 16 bytes.
// This is an identifier, not a secret, attestation or proof of ownership.
// No logging, network startup, eFuse writes or mutable base MAC fallback.
bool read_fixture_board_id(FixtureBoardId& out);
}
