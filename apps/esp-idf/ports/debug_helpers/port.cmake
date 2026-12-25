if(CONFIG_FREERTOS_UNICORE)
    set(without WITHOUT blood_backtrace_other_core)
endif()
blood_replace(COMPONENT esp_system OBJECT debug_helpers SOURCES debug_helpers.c PACKAGE ${CMAKE_CURRENT_LIST_DIR}
              CONFIG FREERTOS_UNICORE FREERTOS_TASK_CREATE_ALLOW_EXT_MEM ${without})
unset(without)
