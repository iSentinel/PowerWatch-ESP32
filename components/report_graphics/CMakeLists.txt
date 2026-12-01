idf_component_register(SRCS "indexed_png.cpp" "report_font.cpp" "voltage_report.cpp" "photo_multipart.cpp" "schedule_report.cpp" INCLUDE_DIRS "include" REQUIRES energy_schedule)
target_compile_features(${COMPONENT_LIB} PRIVATE cxx_std_17)
