idf_component_register(SRCS "shelly_decode.cpp" INCLUDE_DIRS "include"
    REQUIRES power_core json)
target_compile_features(${COMPONENT_LIB} PRIVATE cxx_std_17)
