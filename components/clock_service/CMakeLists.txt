idf_component_register(SRCS "clock_service.cpp" INCLUDE_DIRS "include"
    PRIV_INCLUDE_DIRS "../network_policy/include"
    REQUIRES esp_netif esp_timer freertos)
target_compile_features(${COMPONENT_LIB} PRIVATE cxx_std_17)

# Optional compile-only primitive; no default runtime activation.
if(CONFIG_MBEDTLS_CMAC_C)
    target_sources(${COMPONENT_LIB} PRIVATE "ntp_cmac.cpp" "ntp_response.cpp" "ntp_session.cpp")
    target_link_libraries(${COMPONENT_LIB} PRIVATE idf::mbedtls)
endif()
