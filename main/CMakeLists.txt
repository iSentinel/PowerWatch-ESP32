idf_component_register(SRCS "main.cpp" "local_management_qa.cpp" "ha_qa.cpp" "espnow_qa.cpp" "history_qa.cpp" "history_live.cpp" INCLUDE_DIRS "../boards/waveshare_s3_geek"
    REQUIRES report_graphics telegram_policy power_core shelly_rpc board_geek settings wifi_station integration_runtime esp_timer freertos esp_system esp_hw_support spi_flash heap
    PRIV_REQUIRES ota_reliability local_management mbedtls ha_projection espnow_projection)
target_compile_features(${COMPONENT_LIB} PRIVATE cxx_std_17)
