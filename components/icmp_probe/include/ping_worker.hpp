#pragma once
#include "icmp_packet.hpp"
#include "ping_snapshot.hpp"
#include "paired_ping.hpp"
#include "esp_err.h"

namespace powerwatch {
// Single boot-lifetime worker with immutable, explicitly admitted target.
// No settings reader or automatic startup yet.
esp_err_t start_ping_worker(const IPv4& target, bool opt_in);
PingSnapshot ping_worker_snapshot();
// Mutually exclusive with the single-target worker, boot-lifetime owner.
esp_err_t start_paired_ping_worker(const IPv4& meter,const IPv4& reference,bool opt_in);
PairedPingSnapshot paired_ping_snapshot();
}
