idf_component_register(SRCS "integration_runtime.cpp" INCLUDE_DIRS "include"
    PRIV_INCLUDE_DIRS "../integration_policy/include"
    REQUIRES https_transport clock_service)
target_compile_features(${COMPONENT_LIB} PRIVATE cxx_std_17)
