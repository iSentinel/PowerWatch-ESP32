idf_component_register(SRCS "integration_runtime.cpp" "transport_worker.cpp" "hybrid_nvs.cpp" "local_hybrid.cpp" "power_check_runtime.cpp" "telegram_worker.cpp" "device_facts.cpp" INCLUDE_DIRS "include" "../integration_policy/include"
    REQUIRES log telegram_policy https_transport clock_service freertos icmp_probe shelly_rpc nvs_flash wifi_station esp_wifi esp_system esp_timer)
target_compile_features(${COMPONENT_LIB} PRIVATE cxx_std_17)
