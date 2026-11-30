idf_component_register(SRCS "icmp_probe.cpp"
    INCLUDE_DIRS "include" "../network_policy/include"
    REQUIRES lwip esp_timer esp_hw_support wifi_station)
target_compile_features(${COMPONENT_LIB} PRIVATE cxx_std_17)
