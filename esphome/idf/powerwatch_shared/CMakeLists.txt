# Tested modules of the native firmware, compiled for the ESPHome build.
# The files stay in components/, so both firmwares share one copy.
# The files in this folder replace the parts that ESPHome already does:
# Wi-Fi, the clock and reading settings.
set(shared "${CMAKE_CURRENT_LIST_DIR}/../../../components")

idf_component_register(
    SRCS
        "clock.cpp"
        "station.cpp"
        "telegram_settings.cpp"
        "${shared}/board_geek/monitor_model.cpp"
        "${shared}/energy_schedule/json_stream.cpp"
        "${shared}/energy_schedule/kyiv_time.cpp"
        "${shared}/energy_schedule/outage_fetch.cpp"
        "${shared}/energy_schedule/outage_mirror.cpp"
        "${shared}/energy_schedule/outage_plan.cpp"
        "${shared}/https_transport/https_transport.cpp"
        "${shared}/icmp_probe/icmp_probe.cpp"
        "${shared}/icmp_probe/ping_worker.cpp"
        "${shared}/integration_runtime/health_worker.cpp"
        "${shared}/integration_runtime/schedule_worker.cpp"
        "${shared}/integration_runtime/telegram_worker.cpp"
        "${shared}/power_core/outage_journal.cpp"
        "${shared}/power_core/power_state.cpp"
        "${shared}/reliability/supervisor_policy.cpp"
        "${shared}/report_graphics/indexed_png.cpp"
        "${shared}/report_graphics/photo_multipart.cpp"
        "${shared}/report_graphics/report_font.cpp"
        "${shared}/report_graphics/voltage_report.cpp"
        "${shared}/shelly_rpc/shelly_decode.cpp"
        "${shared}/shelly_rpc/shelly_digest.cpp"
        "${shared}/shelly_rpc/shelly_transport.cpp"
        "${shared}/shelly_rpc/shelly_worker.cpp"
        "${shared}/telegram_policy/bot_post.cpp"
        "${shared}/telegram_policy/bot_reply.cpp"
        "${shared}/telegram_policy/day_report.cpp"
        "${shared}/telegram_policy/delivery_nvs.cpp"
        "${shared}/telegram_policy/journal_nvs.cpp"
        "${shared}/telegram_policy/outage_report.cpp"
        "${shared}/telegram_policy/telegram_profile.cpp"
        "${shared}/telegram_policy/voltage_day.cpp"
        "${shared}/telegram_policy/voltage_week.cpp"
    INCLUDE_DIRS
        "include"
        "${shared}/board_geek/include"
        "${shared}/clock_service/include"
        "${shared}/energy_schedule/include"
        "${shared}/https_transport/include"
        "${shared}/icmp_probe/include"
        "${shared}/integration_policy/include"
        "${shared}/integration_runtime/include"
        "${shared}/network_policy/include"
        "${shared}/power_core/include"
        "${shared}/pw_common/include"
        "${shared}/reliability/include"
        "${shared}/report_graphics/include"
        "${shared}/settings/include"
        "${shared}/shelly_rpc/include"
        "${shared}/telegram_policy/include"
        "${shared}/wifi_station/include"
    REQUIRES
        esp_http_client esp_hw_support esp_netif esp_system esp_timer
        freertos log lwip mbedtls nvs_flash)
