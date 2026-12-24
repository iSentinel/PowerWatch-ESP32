idf_component_register(SRCS "shelly_decode.cpp" "shelly_transport.cpp" "shelly_digest.cpp" "shelly_worker.cpp" "shelly_profile.cpp" INCLUDE_DIRS "include" "../network_policy/include"
    REQUIRES power_core reliability pw_common json esp_http_client esp_timer wifi_station mbedtls esp_hw_support freertos nvs_flash)
target_compile_features(${COMPONENT_LIB} PRIVATE cxx_std_17)
