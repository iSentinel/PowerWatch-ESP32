idf_component_register(SRCS "ota_p256.cpp" "ota_journal.cpp" INCLUDE_DIRS "include" REQUIRES mbedtls)
target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)
