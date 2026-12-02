#pragma once
#include "minute_aggregate.hpp"

namespace powerwatch::graphics {
// Fixed schema-1 record; explicit LE fields, CRC32 for accidental damage.
struct MinuteRecord {
    IPv4 meter{};
    std::uint64_t boot=0;
    MinuteAggregate minute{};
};
using MinuteBytes=std::array<std::uint8_t,72>;
bool valid_minute_record(const MinuteRecord& record);
bool encode_minute(const MinuteRecord& record,MinuteBytes& out);
bool decode_minute(const MinuteBytes& bytes,MinuteRecord& out);
}
