idf_component_register(SRCS "indexed_png.cpp" "report_font.cpp" "voltage_report.cpp" "history_projection.cpp" "history_ring.cpp" "history_measurement.cpp" "history_collector.cpp" "photo_multipart.cpp" "schedule_report.cpp" INCLUDE_DIRS "include" "../network_policy/include" REQUIRES energy_schedule power_core shelly_rpc)
target_compile_features(${COMPONENT_LIB} PRIVATE cxx_std_17)
