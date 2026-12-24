#include "boot_smoke.hpp"
#include "bot_post.hpp"
#include "bot_reply.hpp"
#include "delivery_nvs.hpp"
#include "hybrid_display.hpp"
#include "integration_runtime.hpp"
#include "monitor_model.hpp"
#include "power_state.hpp"
#include "shelly_decode.hpp"
#include "shelly_profile.hpp"
#include "shelly_transport.hpp"
#include "shelly_worker.hpp"
#include "telegram_profile.hpp"
#include "telegram_runtime.hpp"
#include "telegram_worker.hpp"
#include "voltage_report.hpp"
#include "esp_log.h"
#include <atomic>

namespace powerwatch {
namespace {
constexpr char tag[] = "powerwatch";

// Log the result of one check and pass it through.
bool report(bool passed, const char* name) {
    if (passed) ESP_LOGI(tag, "Offline %s smoke PASS", name);
    else ESP_LOGE(tag, "Offline %s smoke FAIL", name);
    return passed;
}

bool shelly_smoke() {
    const IPv4 address{192, 168, 1, 1};
    const auto fixture = decode_em_status(
        R"({"id":0,"a_voltage":null,"b_voltage":0,"c_voltage":0})", 0);
    const std::atomic_bool cancelled{true};
    const auto rpc = read_shelly(address, false, cancelled);
    const auto meter_worker = start_shelly_worker(address, false, {});
    ShellyProfile credentials;
    return !load_shelly_profile(false, address, credentials) &&
           meter_worker == ESP_ERR_INVALID_STATE &&
           shelly_worker_snapshot().state == MainsState::unknown &&
           rpc.error == ESP_ERR_INVALID_STATE &&
           !rpc.reading.observation.received && rpc.cleanup_ok &&
           fixture.result == ShellyDecode::ok &&
           classify(fixture.observation, 0, 15000, 30) == MainsState::unknown;
}

bool monitor_smoke() {
    const auto monitor = monitor_model({}, MainsState::unknown, 0, false, false);
    const auto hybrid = hybrid_display_model({}, {}, {}, 0, false);
    return hybrid.status == MonitorStatus::unknown &&
           monitor.status == MonitorStatus::unknown &&
           monitor.voltage[0][0] == '-';
}

bool telegram_smoke() {
    DeliveryNvs delivery_store(false);
    DeliveryRecord delivery_bytes{};
    const auto reply = decode_bot_reply("{}", 200, false, {});
    const std::atomic_bool cancel_post{false};
    TelegramProfile profile;
    const bool loaded = load_telegram_profile(false, {}, profile);
    TelegramRuntime telegram(false);
    const bool configured = telegram.prepare_profile(profile, 1, false, 0);
    const auto idle = telegram.step({}, nullptr, nullptr, cancel_post);
    const auto denied_post = bot_post({}, {}, nullptr, 0, false, false, cancel_post);
    const auto denied_worker = start_telegram_worker({}, 0, false, nullptr);
    return denied_worker == ESP_ERR_INVALID_STATE &&
           telegram_worker_phase() == TelegramPhase::disabled &&
           !configured && !loaded && idle == ChainResult::idle &&
           denied_post.error == ESP_ERR_INVALID_STATE &&
           !denied_post.authenticated_complete &&
           !delivery_store.read(delivery_bytes) &&
           reply.outcome == RetryResult::uncertain;
}

bool graphics_smoke() {
    // Link the graphics path without generating a report or opening a sink.
    return !graphics::voltage_report_png({}, nullptr, nullptr) &&
           graphics::report_png_size == 181551;
}
}  // namespace

bool run_boot_smoke() {
    const auto state = classify({}, 0, 15000, 30.0F);
    ESP_LOGI(tag, "Initial state=%s; integrations disabled",
             state == MainsState::unknown ? "unknown" : "invalid");
    return report(integration_offline_smoke(), "integration admission") &&
           report(shelly_smoke(), "Shelly decoder") &&
           report(monitor_smoke(), "monitor model") &&
           report(telegram_smoke(), "Telegram admission") &&
           report(graphics_smoke(), "graphics admission");
}
}  // namespace powerwatch
