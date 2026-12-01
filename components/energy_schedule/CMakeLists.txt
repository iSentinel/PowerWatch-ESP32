idf_component_register(SRCS "energy_schedule.cpp" "schedule_cache.cpp" "kyiv_time.cpp" "local_schedule.cpp" "schedule_display.cpp" "yasno_day.cpp" "yasno_batch.cpp" "schedule_profile.cpp" INCLUDE_DIRS "include"
    PRIV_INCLUDE_DIRS "../network_policy/include")
target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)
