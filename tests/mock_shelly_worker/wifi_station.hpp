#pragma once
#include "icmp_packet.hpp"
namespace powerwatch {
bool station_ready();
bool station_local_target(const IPv4&);
}
