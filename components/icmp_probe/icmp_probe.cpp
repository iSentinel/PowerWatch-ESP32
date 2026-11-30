#include "icmp_probe.hpp"
#include "wifi_station.hpp"
#include "esp_random.h"
#include "esp_timer.h"
#include "lwip/sockets.h"
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>

namespace powerwatch {
namespace {
constexpr std::int64_t budget_us = 1000000;

bool admitted(const IPv4& target, const std::atomic_bool& cancel) {
    return !cancel.load() && station_local_target(target);
}

PingSample receive_reply(int fd, const IPv4& target, const EchoPacket& packet,
                         const std::atomic_bool& cancel, std::int64_t start) {
    std::array<std::uint8_t, 128> buffer{};
    while (admitted(target, cancel)) {
        const auto elapsed = esp_timer_get_time() - start;
        if (elapsed >= budget_us) return PingSample::timeout;
        fd_set readers;
        FD_ZERO(&readers);
        FD_SET(fd, &readers);
        timeval wait{0, 50000};
        const int ready = select(fd + 1, &readers, nullptr, nullptr, &wait);
        if (ready < 0) return PingSample::local_error;
        if (!ready) continue;
        sockaddr_in source{};
        socklen_t length = sizeof(source);
        const auto count = recvfrom(fd, buffer.data(), buffer.size(), 0,
            reinterpret_cast<sockaddr*>(&source), &length);
        if (count < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) continue;
            return PingSample::local_error;
        }
        if (!admitted(target, cancel)) return PingSample::local_error;
        if (esp_timer_get_time() - start >= budget_us) return PingSample::timeout;
        if (length == sizeof(source) && source.sin_family == AF_INET &&
            std::memcmp(&source.sin_addr.s_addr, target.data(), target.size()) == 0 &&
            echo_matches(buffer.data(), static_cast<std::size_t>(count), target, packet))
            return PingSample::reply;
    }
    return PingSample::local_error;
}

PingSample send_probe(int fd, const IPv4& target,
                      const std::atomic_bool& cancel) {
    if (fd >= FD_SETSIZE || fcntl(fd, F_SETFL, O_NONBLOCK) < 0 || !admitted(target, cancel))
        return PingSample::local_error;
    sockaddr_in address{};
    address.sin_family = AF_INET;
    std::memcpy(&address.sin_addr.s_addr, target.data(), target.size());
    const auto nonce = (static_cast<std::uint64_t>(esp_random()) << 32) | esp_random();
    const auto packet = make_echo(esp_random(), nonce);
    const auto start = esp_timer_get_time();
    const auto sent = sendto(fd, packet.data(), packet.size(), 0,
        reinterpret_cast<const sockaddr*>(&address), sizeof(address));
    if (sent != static_cast<ssize_t>(packet.size())) return PingSample::local_error;
    return receive_reply(fd, target, packet, cancel, start);
}
}

ProbeResult probe_icmp(const IPv4& target, bool opt_in,
                       const std::atomic_bool& cancel) {
    if (!opt_in || !private_target(target) || !admitted(target, cancel)) return {};
    const int fd = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);
    if (fd < 0) return {};
    auto sample = send_probe(fd, target, cancel);
    if (!admitted(target, cancel)) sample = PingSample::local_error;
    const bool cleanup = close(fd) == 0;
    return {cleanup ? sample : PingSample::local_error, cleanup};
}
}
