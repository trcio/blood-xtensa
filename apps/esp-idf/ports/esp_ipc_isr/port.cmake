if(CONFIG_ESP_IPC_ISR_ENABLE)
    blood_replace(COMPONENT esp_system OBJECT esp_ipc_isr SOURCES esp_ipc_isr.c PACKAGE ${CMAKE_CURRENT_LIST_DIR}
                  CONFIG FREERTOS_SMP)
else()
    message(STATUS "Blood: one core has no other to call, so esp_ipc_isr stays out")
endif()
