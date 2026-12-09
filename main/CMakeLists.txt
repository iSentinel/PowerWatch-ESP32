if(CONFIG_POWERWATCH_TLS_FIXTURE_QA OR CONFIG_POWERWATCH_TLS_READ_ONLY_QA)
    if(CONFIG_POWERWATCH_TLS_FIXTURE_QA AND CONFIG_POWERWATCH_TLS_READ_ONLY_QA)
        message(FATAL_ERROR "TLS QA profiles must be mutually exclusive")
    endif()
    foreach(option IN ITEMS LOCAL_HYBRID SCHEDULE_PREVIEW LOCAL_MANAGEMENT_QA HA_QA ESPNOW_QA HISTORY_QA HISTORY_LIVE SD_PROBE)
        if(CONFIG_POWERWATCH_${option})
            message(FATAL_ERROR "TLS fixture QA profile must be exclusive")
        endif()
    endforeach()
    if(CONFIG_POWERWATCH_TLS_READ_ONLY_QA)
        set(pw_sources "tls_read_only_qa.cpp")
    else()
        set(pw_sources "tls_fixture_qa.cpp")
    endif()
else()
    set(pw_sources "main.cpp" "local_management_qa.cpp" "ha_qa.cpp" "espnow_qa.cpp" "history_qa.cpp" "history_live.cpp")
endif()
idf_component_register(SRCS ${pw_sources} INCLUDE_DIRS "../boards/waveshare_s3_geek"
    REQUIRES report_graphics telegram_policy power_core shelly_rpc board_geek settings wifi_station integration_runtime esp_timer freertos esp_system esp_hw_support spi_flash heap
    PRIV_REQUIRES ota_reliability local_management mbedtls ha_projection espnow_projection)
target_compile_features(${COMPONENT_LIB} PRIVATE cxx_std_17)

if(CONFIG_POWERWATCH_TLS_FIXTURE_QA)
    # Retain the deliberately disarmed anchor for compile/link QA only.
    # app_main does not call it; no automatic test execution.
    target_link_libraries(${COMPONENT_LIB} INTERFACE "-u pw_tls_fixture_qa_compile_anchor")
endif()
