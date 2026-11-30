#pragma once
#include "icmp_packet.hpp"
#include "ping_snapshot.hpp"
#include "esp_err.h"

namespace powerwatch {
// Single boot-lifetime worker with immutable, explicitly admitted target.
// No settings reader or automatic startup yet.
esp_err_t start_ping_worker(const IPv4& target, bool opt_in);
PingSnapshot ping_worker_snapshot();
}
