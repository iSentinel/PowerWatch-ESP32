#pragma once
#include "fixture_tls_context.hpp"
#include "fixture_tls_socket.hpp"
#include "fixture_tls_resources.hpp"

namespace powerwatch::management {
// All values are observed wall durations in monotonic milliseconds.
// Handshake includes TLS context teardown; cleanup is outer owner release.
struct FixtureTlsTiming {
    std::uint64_t setup_ms=0,connect_ms=0,handshake_ms=0,cleanup_ms=0,total_ms=0;
    bool valid=false,within_budget=false,finished=false;
};
// Own both QA resources. No application I/O or caller-visible SSL/socket handle.
class FixtureTlsLoopback {
public:
    FixtureTlsLoopback(const FixtureTlsPin::Digest& root,const FixtureTlsPin::Digest& leaf,
        QualifiedTime& clock,FixtureTlsHandshake::Gate gate,
        FixtureTlsHandshake::Now now,void* context,
        FixtureTlsResources::Probe probe=nullptr,void* probe_context=nullptr)
        :clock_(clock),gate_(gate),now_(now),context_(context),
         resources_(probe,probe_context),
         socket_(clock,shared_gate,shared_now,this),
         tls_(root,leaf,clock,shared_gate,shared_now,this) {}
    ~FixtureTlsLoopback() { close(); }
    FixtureTlsLoopback(const FixtureTlsLoopback&)=delete;
    FixtureTlsLoopback& operator=(const FixtureTlsLoopback&)=delete;
    FixtureHandshakeState start(std::uint16_t port,const unsigned char* der,std::size_t size);
    FixtureHandshakeState step();
    void close();
    FixtureTlsTiming timing() const { return timing_; }
    const FixtureTlsResources& resources() const { return resources_; }
    static constexpr std::uint64_t budget_ms=10000;
private:
    enum class Phase { setup,connect,handshake,cleanup };
    static bool shared_gate(void* context);
    static TimeCheck shared_now(void* context);
    bool live();
    bool observe(TimeCheck check);
    bool sample();
    void advance(Phase phase);
    FixtureHandshakeState finish(FixtureHandshakeState result);
    QualifiedTime& clock_;
    FixtureTlsHandshake::Gate gate_;
    FixtureTlsHandshake::Now now_;
    void* context_;
    FixtureTlsTiming timing_{};
    FixtureTlsResources resources_;
    Phase phase_=Phase::setup;
    std::uint64_t start_ms_=0,last_ms_=0,phase_ms_=0;
    bool seen_=false,invalid_=false,revoked_=false;
    FixtureTlsSocket socket_;
    FixtureTlsContext tls_;
    bool started_=false,closed_=false;
};
}
