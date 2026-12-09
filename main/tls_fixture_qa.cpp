#include "fixture_tls_loopback.hpp"
#include "esp_log.h"

using namespace powerwatch;
using namespace powerwatch::management;

// Compile/link anchor, not an admission API. Even explicit invocation
// cannot open a socket: no authority, pins, gate, time, CA or port.
extern "C" bool pw_tls_fixture_qa_compile_anchor() {
    QualifiedTime clock({0,0});
    FixtureTlsPin::Digest empty{};
    FixtureTlsLoopback owner(empty,empty,clock,nullptr,nullptr,nullptr);
    const auto first=owner.start(0,nullptr,0);
    const auto next=owner.step();
    owner.close();
    return first==FixtureHandshakeState::denied &&
        next==FixtureHandshakeState::denied;
}

extern "C" void app_main() {
    ESP_LOGI("pw_tls_qa","TLS fixture QA DISARMED; no automatic invocation");
}
