include(${BLOOD_ESP_IDF_DIR}/idf/kernel.cmake)
# Without this option timers.c is empty.
if(CONFIG_FREERTOS_USE_TIMERS)
    blood_replace_kernel(timers ${CMAKE_CURRENT_LIST_DIR}
                         CONFIG FREERTOS_TIMER_QUEUE_LENGTH FREERTOS_TIMER_TASK_PRIORITY
                                FREERTOS_TIMER_SERVICE_TASK_CORE_AFFINITY FREERTOS_QUEUE_REGISTRY_SIZE)
endif()
