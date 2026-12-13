idf_component_register(SRCS "clock_service.cpp" INCLUDE_DIRS "include"
    PRIV_INCLUDE_DIRS "../network_policy/include"
    REQUIRES pw_common esp_netif esp_timer freertos)
target_compile_features(${COMPONENT_LIB} PRIVATE cxx_std_17)
