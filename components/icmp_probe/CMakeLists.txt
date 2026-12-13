idf_component_register(SRCS "icmp_probe.cpp" "ping_worker.cpp"
    INCLUDE_DIRS "include" "../network_policy/include"
    REQUIRES pw_common lwip esp_timer esp_hw_support wifi_station freertos)
target_compile_features(${COMPONENT_LIB} PRIVATE cxx_std_17)
