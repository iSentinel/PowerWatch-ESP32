idf_component_register(SRCS "wifi_station.cpp"
    INCLUDE_DIRS "include"
    PRIV_INCLUDE_DIRS "../network_policy/include"
    REQUIRES settings reliability pw_common esp_wifi esp_event esp_netif esp_timer freertos nvs_flash)
target_compile_features(${COMPONENT_LIB} PRIVATE cxx_std_17)
