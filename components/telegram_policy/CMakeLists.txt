idf_component_register(SRCS "bot_reply.cpp" "delivery_nvs.cpp" INCLUDE_DIRS "include"
    REQUIRES power_core json nvs_flash)
target_compile_features(${COMPONENT_LIB} PRIVATE cxx_std_17)
