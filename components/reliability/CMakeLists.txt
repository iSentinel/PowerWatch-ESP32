idf_component_register(SRCS "reliability.cpp" "supervisor_policy.cpp"
    INCLUDE_DIRS "include"
    REQUIRES esp_system esp_hw_support app_update freertos log)
target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)
