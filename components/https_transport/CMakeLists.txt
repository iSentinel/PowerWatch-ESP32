idf_component_register(SRCS "https_transport.cpp"
    INCLUDE_DIRS "include"
    PRIV_INCLUDE_DIRS "../integration_policy/include"
    REQUIRES esp_http_client mbedtls esp_timer freertos)
target_compile_features(${COMPONENT_LIB} PRIVATE cxx_std_17)
