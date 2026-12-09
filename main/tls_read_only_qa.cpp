#include "fixture_entropy_evidence.hpp"
#include "esp_log.h"

extern "C" void app_main() {
    using namespace powerwatch::management;
    const auto state=read_fixture_source_passive();
    if (state==FixtureSourceState::inactive)
        ESP_LOGI("pw_tls_ro","TLS read-only diagnostic: source=inactive; no activation");
    else
        ESP_LOGI("pw_tls_ro","TLS read-only diagnostic: source=unknown; no activation");
}
