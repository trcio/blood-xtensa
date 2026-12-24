if(CONFIG_ESP_INT_WDT)
    blood_replace(COMPONENT esp_system OBJECT int_wdt SOURCES int_wdt.c PACKAGE ${CMAKE_CURRENT_LIST_DIR}
                  CONFIG ESP_INT_WDT_CHECK_CPU1 ESP_INT_WDT_TIMEOUT_MS ESP32_ECO3_CACHE_LOCK_FIX ESP_SYSTEM_CHECK_INT_LEVEL_5
                         FREERTOS_HZ BTDM_CTRL_HLI BTDM_CTRL_PINNED_TO_CORE)
else()
    message(STATUS "Blood: no interrupt watchdog in this app, so int_wdt stays out")
endif()
