idf_component_register(SRCS "ha_voltage.cpp" "ha_startup.cpp" "ha_periodic.cpp" "ha_qa_smoke.cpp" "mqtt_confirmation.cpp" "mqtt_events.cpp" "mqtt_dispatch.cpp" "mqtt_sdk_events.cpp" "mqtt_sdk_qa.cpp" INCLUDE_DIRS "include" REQUIRES local_management freertos mqtt mbedtls)
target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)
