# With SystemView, C's yield also records an event, through a macro of esp_app_trace's.
if(CONFIG_APPTRACE_SV_ENABLE)
    message(STATUS "Blood: crosscore_int.c stays C with CONFIG_APPTRACE_SV_ENABLE")
else()
    set(BLOOD_CROSSCORE_WITHOUT)
    if(NOT CONFIG_ESP_TASK_WDT_EN)
        set(BLOOD_CROSSCORE_WITHOUT WITHOUT esp_crosscore_int_send_twdt_abort)
    endif()
    blood_replace(COMPONENT esp_system OBJECT crosscore_int SOURCES crosscore_int.c PACKAGE ${CMAKE_CURRENT_LIST_DIR}
                  CONFIG FREERTOS_NUMBER_OF_CORES ESP_SYSTEM_GDBSTUB_RUNTIME ESP_TASK_WDT_EN ${BLOOD_CROSSCORE_WITHOUT})
endif()
