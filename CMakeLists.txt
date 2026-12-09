cmake_minimum_required(VERSION 3.16)
set(PROJECT_VER "0.1.0-dev")
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(powerwatch)

# SDK HTTP/transport logs can include credentials, request paths and peer names.
# Set the compile-time local limit, not a mutable per-request global log level.
foreach(component IN ITEMS esp_http_client tcp_transport esp-tls)
    idf_component_get_property(sdk_lib ${component} COMPONENT_LIB)
    target_compile_definitions(${sdk_lib} PRIVATE LOG_LOCAL_LEVEL=0)
endforeach()
if(CONFIG_MBEDTLS_DEBUG)
    message(FATAL_ERROR "PowerWatch requires mbedTLS debugging disabled")
endif()
