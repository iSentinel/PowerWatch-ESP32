#pragma once
#include "voltage_history.hpp"
#include <array>
#include <cstddef>
#include <cstdint>

namespace powerwatch {
// Offline record codec: little endian, 24 bytes, no native ABI padding.
// CRC detects accidental corruption, not authenticity or durable commit.
using HistoryRecord=std::array<std::uint8_t,24>;

inline std::uint32_t history_crc(const HistoryRecord& bytes) {
    std::uint32_t crc=0xffffffffU;
    for (std::size_t i=0;i<20;++i) {
        crc^=bytes[i];
        for (unsigned bit=0;bit<8;++bit)
            crc=(crc>>1)^((crc&1U)?0xedb88320U:0U);
    }
    return crc^0xffffffffU;
}

inline bool valid_history_record(const HistoryReading& row) {
    if (!row.valid_mask || row.valid_mask>7) return false;
    for (std::size_t i=0;i<3;++i) {
        if (row.decivolts[i]>4000) return false;
        if (!(row.valid_mask&(1U<<i)) && row.decivolts[i]) return false;
    }
    return true;
}

inline bool encode_history_record(const HistoryReading& row,HistoryRecord& out) {
    out={};
    if (!valid_history_record(row)) return false;
    out[0]='P'; out[1]='W'; out[2]='H'; out[3]=1;
    for (unsigned i=0;i<8;++i)
        out[4+i]=static_cast<std::uint8_t>(row.observed_ms>>(8*i));
    for (unsigned i=0;i<3;++i) {
        out[12+i*2]=static_cast<std::uint8_t>(row.decivolts[i]);
        out[13+i*2]=static_cast<std::uint8_t>(row.decivolts[i]>>8);
    }
    out[18]=row.valid_mask;
    const auto crc=history_crc(out);
    for (unsigned i=0;i<4;++i)
        out[20+i]=static_cast<std::uint8_t>(crc>>(8*i));
    return true;
}

inline bool decode_history_record(const HistoryRecord& in,HistoryReading& out) {
    out={};
    if (in[0]!='P' || in[1]!='W' || in[2]!='H' || in[3]!=1 || in[19])
        return false;
    std::uint32_t crc=0;
    for (unsigned i=0;i<4;++i) crc|=std::uint32_t(in[20+i])<<(8*i);
    if (crc!=history_crc(in)) return false;
    HistoryReading row{};
    for (unsigned i=0;i<8;++i) row.observed_ms|=std::uint64_t(in[4+i])<<(8*i);
    for (unsigned i=0;i<3;++i)
        row.decivolts[i]=std::uint16_t(in[12+i*2])|(std::uint16_t(in[13+i*2])<<8);
    row.valid_mask=in[18];
    if (!valid_history_record(row)) return false;
    out=row;
    return true;
}

// In-memory prefix inspection only: do not resynchronize after corruption.
// Caller must independently establish one boot/source scope and file bounds.
enum class HistoryTail { clean, partial, invalid, out_of_order };
struct HistoryPrefix {
    std::size_t records=0;
    std::uint64_t last_ms=0;
    HistoryTail tail=HistoryTail::clean;
};

inline HistoryPrefix inspect_history_prefix(const std::uint8_t* data,
                                             std::size_t size) {
    HistoryPrefix result{};
    if (!data && size) {
        result.tail=HistoryTail::invalid;
        return result;
    }
    HistoryRecord bytes{};
    while (size>=bytes.size()) {
        for (std::size_t i=0;i<bytes.size();++i) bytes[i]=data[i];
        HistoryReading row{};
        if (!decode_history_record(bytes,row)) {
            result.tail=HistoryTail::invalid;
            return result;
        }
        if (result.records && row.observed_ms<=result.last_ms) {
            result.tail=HistoryTail::out_of_order;
            return result;
        }
        ++result.records;
        result.last_ms=row.observed_ms;
        data+=bytes.size();
        size-=bytes.size();
    }
    if (size) result.tail=HistoryTail::partial;
    return result;
}
}
