idf_component_register(SRCS "settings_probe.cpp"
    INCLUDE_DIRS "include" REQUIRES nvs_flash)
target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)
