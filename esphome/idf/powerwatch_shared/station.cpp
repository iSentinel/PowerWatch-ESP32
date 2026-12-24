#include "wifi_station.hpp"

#include "esp_netif.h"
#include "local_subnet.hpp"

namespace powerwatch {
namespace {
IPv4 to_bytes(const esp_ip4_addr_t& ip) {
    return {esp_ip4_addr1(&ip), esp_ip4_addr2(&ip), esp_ip4_addr3(&ip),
            esp_ip4_addr4(&ip)};
}

// Address of the Wi-Fi client that ESPHome runs. False when offline.
bool read_address(esp_netif_ip_info_t& info) {
    auto* station = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
    return station && esp_netif_is_netif_up(station) &&
           esp_netif_get_ip_info(station, &info) == ESP_OK && info.ip.addr != 0;
}
}  // namespace

bool station_ready() {
    esp_netif_ip_info_t info{};
    return read_address(info);
}

bool station_local_target(const IPv4& target) {
    esp_netif_ip_info_t info{};
    return read_address(info) &&
           local_unicast(target, to_bytes(info.ip), to_bytes(info.netmask));
}
}  // namespace powerwatch
