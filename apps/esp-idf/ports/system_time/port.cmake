# Without this option the C file is empty: something else tells the time.
if(CONFIG_ESP_TIME_FUNCS_USE_ESP_TIMER)
    blood_replace(COMPONENT esp_timer OBJECT system_time SOURCES system_time.c PACKAGE ${CMAKE_CURRENT_LIST_DIR}
                  CONFIG ESP_TIME_FUNCS_USE_RTC_TIMER)
endif()
