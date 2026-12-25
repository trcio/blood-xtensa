idf_component_register(SRCS trace.c test_clocks.c test_chip.c test_system.c PRIV_INCLUDE_DIRS $ENV{IDF_PATH}/components/esp_system/port/include/private
                       REQUIRES esp_hw_support efuse esp_system esp_mm esp_timer hal soc unity test_utils WHOLE_ARCHIVE)
# The C these cases test calls these: a case can give the answers itself, or catch what would end the program.
foreach(name esp_efuse_read_field_blob efuse_hal_chip_revision rtc_clk_cal rtc_time_get rtc_isr_register esp_restart_noos
             esp_rom_software_reset_system __assert_func abort)
    target_link_libraries(${COMPONENT_LIB} INTERFACE "-Wl,--wrap=${name}")
endforeach()
