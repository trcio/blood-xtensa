blood_replace(COMPONENT esp_hw_support OBJECT rtc_clk SOURCES rtc_clk.c PACKAGE ${CMAKE_CURRENT_LIST_DIR}
              CONFIG ESPTOOLPY_FLASHFREQ_80M RTC_EXT_CRYST_ADDIT_CURRENT RTC_EXT_CRYST_ADDIT_CURRENT_V2
              ALIASES rtc_get_xtal=rtc_clk_xtal_freq_get)
