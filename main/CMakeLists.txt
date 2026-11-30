idf_component_register(SRCS "main.cpp" INCLUDE_DIRS "../boards/waveshare_s3_geek"
    REQUIRES power_core esp_system esp_hw_support spi_flash heap)
target_compile_features(${COMPONENT_LIB} PRIVATE cxx_std_17)
