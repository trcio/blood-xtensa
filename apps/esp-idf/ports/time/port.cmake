if(CONFIG_ESP_TIME_FUNCS_USE_NONE)
    message(STATUS "Blood: time.c stays C with CONFIG_ESP_TIME_FUNCS_USE_NONE")
else()
    blood_replace(COMPONENT newlib OBJECT time SOURCES time.c PACKAGE ${CMAKE_CURRENT_LIST_DIR}
                  CONFIG FREERTOS_HZ
                  RENAME blood_clock_gettime=clock_gettime)
endif()
