idf_component_register(SRCS "probe.cpp" "runtime_fixture.cpp" "runtime_entry.cpp"
    INCLUDE_DIRS "../../../components/power_core/include"
                 "../../../components/network_policy/include"
                 "../../../components/integration_runtime/include"
    REQUIRES freertos esp_timer)
target_compile_features(${COMPONENT_LIB} PRIVATE cxx_std_17)
target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror -fstack-usage)
