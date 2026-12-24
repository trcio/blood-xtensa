if(CONFIG_ESP_TASK_WDT_EN)
    blood_replace(COMPONENT esp_system OBJECT task_wdt SOURCES task_wdt.c PACKAGE ${CMAKE_CURRENT_LIST_DIR}
                  CONFIG FREERTOS_NUMBER_OF_CORES FREERTOS_SMP)
else()
    message(STATUS "Blood: no task watchdog in this app, so task_wdt stays out")
endif()
