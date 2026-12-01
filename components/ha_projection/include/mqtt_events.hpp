#pragma once
#include <array>
#include <atomic>
#include <cstdint>

namespace powerwatch::ha {
enum class MqttEventKind { none, connected, published, disconnected, error, deleted };
struct MqttEvent {
    std::uint64_t generation=0;
    MqttEventKind kind=MqttEventKind::none;
    int packet_id=0;
};
enum class EventRead { empty, ready, rejected };

// Single producer callback context, single consumer owner. Fresh instance
// per client generation. Lifetime/producer serialization are external
// prerequisites; no SDK pointers, data payloads or network I/O.
class MqttEvents {
public:
    static constexpr unsigned capacity=8;
    explicit MqttEvents(std::uint64_t generation):generation_(generation) {}
    MqttEvents(const MqttEvents&)=delete;
    MqttEvents& operator=(const MqttEvents&)=delete;
    bool submit(MqttEvent event);
    EventRead take(MqttEvent& out);
    void cancel() { failed_.store(1); }
    bool rejected() const { return !generation_ || failed_.load()!=0; }
private:
    static constexpr unsigned slots=capacity+1;
    const std::uint64_t generation_;
    std::array<MqttEvent,slots> events_{};
    std::atomic<unsigned> head_{0},tail_{0},failed_{0};
};
static_assert(std::atomic<unsigned>::is_always_lock_free);
static_assert(sizeof(MqttEvents)<=192);
}
