#pragma once
#include "fixture_boot_epoch.hpp"

namespace powerwatch::management {
// Versioned fixed-size record. CRC detects accidental damage only.
// Independent trust and rollback evidence remain mandatory.
using FixtureBootBytes=std::array<unsigned char,84>;
bool encode_fixture_boot(const FixtureBootRecord& record,FixtureBootBytes& out);
bool decode_fixture_boot(const unsigned char* data,std::size_t size,
                         FixtureBootRecord& out);
}
