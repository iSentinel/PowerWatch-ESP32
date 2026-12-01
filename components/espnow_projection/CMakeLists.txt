idf_component_register(SRCS "espnow_voltage.cpp" "espnow_receiver.cpp" INCLUDE_DIRS "include" REQUIRES local_management)
target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)
