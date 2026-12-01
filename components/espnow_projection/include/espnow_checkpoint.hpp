#pragma once
#include "espnow_session.hpp"

namespace powerwatch::espnow {
// CRC detects accidental corruption only. No storage or authentication.
using CheckpointRecord=std::array<std::uint8_t,44>;
bool encode_checkpoint(SessionCheckpoint value,CheckpointRecord& out);
bool decode_checkpoint(const CheckpointRecord& record,SessionCheckpoint& out);
}
