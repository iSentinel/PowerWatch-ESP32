idf_component_register(SRCS "energy_schedule.cpp" "schedule_cache.cpp" INCLUDE_DIRS "include"
    REQUIRES network_policy)
target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)
