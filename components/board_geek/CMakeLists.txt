idf_component_register(SRCS "geek_display.cpp" "geek_storage.cpp" "sd_history_mount.cpp" "monitor_model.cpp" "monitor_raster.cpp" "schedule_raster.cpp"
    INCLUDE_DIRS "include"
    PRIV_INCLUDE_DIRS "../../boards/waveshare_s3_geek"
    REQUIRES energy_schedule esp_lcd esp_driver_gpio esp_driver_spi esp_driver_sdmmc sdmmc freertos power_core PRIV_REQUIRES fatfs)
target_compile_features(${COMPONENT_LIB} PRIVATE cxx_std_17)
