#include "wifi_station.hpp"
#include "wifi_record.hpp"
#include "wifi_policy.hpp"
#include "network_readiness.hpp"
#include "local_subnet.hpp"
#include "task_watchdog.hpp"
#include "secure_wipe.hpp"
#include "uptime.hpp"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "esp_wifi_default.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"
#include "nvs.h"
#include <atomic>
#include <cstring>

namespace powerwatch {
namespace {
constexpr char tag[] = "wifi_station";
constexpr EventBits_t started = BIT0;
constexpr EventBits_t stopped = BIT1;
static EventGroupHandle_t events = nullptr;
static esp_netif_t* netif = nullptr;
static wifi_config_t config{};
static bool launched = false;
// Set when the worker has given up; only a restart brings Wi-Fi back.
static std::atomic_bool stopped_for_good{false};
static portMUX_TYPE readiness_lock = portMUX_INITIALIZER_UNLOCKED;
static NetworkSnapshot readiness{};
static IPv4 local_ip{}, local_mask{};

void publish_readiness(bool online, std::uint64_t now) {
    IPv4 ip{}, mask{};
    esp_netif_ip_info_t info{};
    online = online && netif && esp_netif_get_ip_info(netif, &info) == ESP_OK &&
             info.ip.addr != 0;
    if (online) {
        std::memcpy(ip.data(), &info.ip.addr, ip.size());
        std::memcpy(mask.data(), &info.netmask.addr, mask.size());
    }
    portENTER_CRITICAL(&readiness_lock);
    readiness = {online, now};
    local_ip = ip;
    local_mask = mask;
    portEXIT_CRITICAL(&readiness_lock);
}

esp_err_t read_credentials(bool& enabled) {
    enabled = false;
    nvs_handle_t h{};
    auto rc = nvs_open("pw_wifi", NVS_READONLY, &h);
    if (rc == ESP_ERR_NVS_NOT_FOUND) return ESP_OK;
    if (rc != ESP_OK) return rc;
    WifiRecord record{};
    std::size_t length = record.size();
    rc = nvs_get_blob(h, "profile", record.data(), &length);
    nvs_close(h);
    if (rc == ESP_ERR_NVS_NOT_FOUND) rc = ESP_OK;
    else if (rc == ESP_OK) {
        const auto state = length == record.size()
                           ? inspect_wifi_record(record) : WifiRecordState::invalid;
        if (state == WifiRecordState::invalid) rc = ESP_ERR_INVALID_ARG;
        else if (state == WifiRecordState::enabled) {
            std::memcpy(config.sta.ssid, record.data() + 4, record[2]);
            std::memcpy(config.sta.password, record.data() + 36, record[3]);
            config.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;
            config.sta.pmf_cfg.capable = true;
            enabled = true;
        }
    }
    secure_wipe(record.data(), record.size());
    return rc;
}

void lifecycle(void*, esp_event_base_t, int32_t id, void* data) {
    // Registered after default netif handlers; no IP events are consumed.
    if (id == WIFI_EVENT_STA_START) xEventGroupSetBits(events, started);
    if (id == WIFI_EVENT_STA_STOP) xEventGroupSetBits(events, stopped);
    if (id == WIFI_EVENT_STA_DISCONNECTED && data) {
        // Only for diagnostics: the reason code tells a failed handshake
        // or wrong password (15, 202, 204) from a missing access point (201).
        // The connection policy itself still works by polling.
        const auto* info = static_cast<wifi_event_sta_disconnected_t*>(data);
        ESP_LOGW(tag, "STA disconnected: reason=%u rssi=%d",
                 static_cast<unsigned>(info->reason), info->rssi);
    }
}

bool await_event(EventBits_t bit) {
    return (xEventGroupWaitBits(events, bit, pdTRUE, pdFALSE,
                               pdMS_TO_TICKS(2000)) & bit) != 0;
}

esp_err_t initialize() {
    auto rc = esp_netif_init();
    if (rc != ESP_OK) return rc;
    rc = esp_event_loop_create_default();
    if (rc != ESP_OK) return rc;
    netif = esp_netif_create_default_wifi_sta();
    if (!netif) return ESP_ERR_NO_MEM;
    events = xEventGroupCreate();
    if (!events) return ESP_ERR_NO_MEM;
    rc = esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, lifecycle, nullptr);
    if (rc != ESP_OK) return rc;
    wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    init.nvs_enable = 0;
    rc = esp_wifi_init(&init);
    if (rc != ESP_OK) return rc;
    rc = esp_wifi_set_storage(WIFI_STORAGE_RAM);
    if (rc == ESP_OK) rc = esp_wifi_set_mode(WIFI_MODE_STA);
    if (rc == ESP_OK) rc = esp_wifi_set_config(WIFI_IF_STA, &config);
    return rc;
}

esp_err_t reset_ip() {
    auto rc = esp_netif_dhcpc_stop(netif);
    if (rc != ESP_OK && rc != ESP_ERR_ESP_NETIF_DHCP_ALREADY_STOPPED) return rc;
    esp_netif_ip_info_t zero{};
    rc = esp_netif_set_ip_info(netif, &zero);
    if (rc != ESP_OK) return rc;
    return ESP_OK;
}

esp_err_t begin_attempt() {
    // DHCP is restarted explicitly after a confirmed association below.
    xEventGroupClearBits(events, started | stopped);
    auto rc = esp_wifi_start();
    if (rc != ESP_OK) return rc;
    if (!await_event(started)) return ESP_ERR_TIMEOUT;
    rc = reset_ip();
    if (rc != ESP_OK) return rc;
    return esp_wifi_connect();
}

esp_err_t end_attempt() {
    xEventGroupClearBits(events, stopped);
    const auto rc = esp_wifi_stop();
    if (rc != ESP_OK) return rc;
    if (!await_event(stopped)) return ESP_ERR_TIMEOUT;
    return reset_ip();
}

bool associated() {
    wifi_ap_record_t ap{};
    return esp_wifi_sta_get_ap_info(&ap) == ESP_OK;
}

bool fresh_address() {
    esp_netif_ip_info_t ip{};
    return associated() && esp_netif_is_netif_up(netif) &&
           esp_netif_get_ip_info(netif, &ip) == ESP_OK && ip.ip.addr != 0;
}

esp_err_t run_policy(const TaskWatchdog& watchdog) {
    WifiPolicy policy;
    policy.configure(true, uptime_ms());
    bool dhcp_requested = false;
    for (;;) {
        watchdog.feed();
        const auto action = policy.tick(uptime_ms());
        if (action == WifiAction::connect) {
            publish_readiness(false, uptime_ms());
            dhcp_requested = false;
            const auto rc = begin_attempt();
            if (rc != ESP_OK) return rc;
        } else if (action == WifiAction::disconnect) {
            publish_readiness(false, uptime_ms());
            const auto rc = end_attempt();
            if (rc != ESP_OK) return rc;
        }
        if (policy.state() == WifiState::connecting && associated()) {
            if (!dhcp_requested) {
                auto rc = esp_netif_dhcpc_start(netif);
                if (rc != ESP_OK && rc != ESP_ERR_ESP_NETIF_DHCP_ALREADY_STARTED)
                    return rc;
                dhcp_requested = true;
            }
            if (fresh_address()) {
                policy.got_ip(policy.attempt(), uptime_ms());
                ESP_LOGI(tag, "STA online; external integrations disabled");
            }
        } else if (policy.state() == WifiState::online && !fresh_address()) {
            publish_readiness(false, uptime_ms());
            policy.disconnected(policy.attempt(), uptime_ms());
            const auto rc = end_attempt();
            if (rc != ESP_OK) return rc;
            ESP_LOGW(tag, "STA lost; bounded reconnect pending");
        }
        publish_readiness(policy.state() == WifiState::online && fresh_address(), uptime_ms());
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

void worker(void*) {
    auto rc = initialize();
    secure_wipe(&config, sizeof(config));
    {
        TaskWatchdog watchdog;
        if (rc == ESP_OK) rc = run_policy(watchdog);
    }
    publish_readiness(false, uptime_ms());
    ESP_LOGE(tag, "STA stopped: %s", esp_err_to_name(rc));
    // Fail closed: no retries after uncertain driver lifecycle.
    const auto stop_rc = esp_wifi_stop();
    if (stop_rc != ESP_OK && stop_rc != ESP_ERR_WIFI_NOT_INIT &&
        stop_rc != ESP_ERR_WIFI_NOT_STARTED) {
        ESP_LOGE(tag, "STA stop failed: %s", esp_err_to_name(stop_rc));
    }
    stopped_for_good.store(true);
    vTaskDelete(nullptr);
}
}

bool station_stopped() {
    return stopped_for_good.load();
}

bool station_ready() {
    portENTER_CRITICAL(&readiness_lock);
    const auto snapshot = readiness;
    portEXIT_CRITICAL(&readiness_lock);
    return network_ready(snapshot, uptime_ms());
}

bool station_local_target(const std::array<std::uint8_t, 4>& target) {
    portENTER_CRITICAL(&readiness_lock);
    const auto snapshot = readiness;
    const auto ip = local_ip;
    const auto mask = local_mask;
    portEXIT_CRITICAL(&readiness_lock);
    return network_ready(snapshot, uptime_ms()) && local_unicast(target, ip, mask);
}

esp_err_t start_station_if_configured(SettingsState state) {
    if (state != SettingsState::supported) return ESP_OK;
    if (launched) return ESP_ERR_INVALID_STATE;
    bool enabled = false;
    const auto rc = read_credentials(enabled);
    if (rc != ESP_OK || !enabled) {
        secure_wipe(&config, sizeof(config));
        return rc;
    }
    launched = true;
    if (xTaskCreate(worker, "pw_wifi", 6144, nullptr, 4, nullptr) != pdPASS) {
        secure_wipe(&config, sizeof(config));
        return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}
}
