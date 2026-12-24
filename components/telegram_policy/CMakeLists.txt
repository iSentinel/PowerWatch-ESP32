idf_component_register(SRCS "board_settings.cpp" "bot_reply.cpp" "delivery_nvs.cpp" "bot_post.cpp" "telegram_profile.cpp" "telegram_profile_nvs.cpp" "journal_nvs.cpp" "outage_report.cpp" "voltage_csv.cpp" "voltage_day.cpp" "voltage_events.cpp" "day_report.cpp" "voltage_week.cpp" "device_report.cpp" INCLUDE_DIRS "include"
    REQUIRES pw_common report_graphics energy_schedule shelly_rpc power_core json nvs_flash esp_http_client mbedtls esp_timer)
target_compile_features(${COMPONENT_LIB} PRIVATE cxx_std_17)
