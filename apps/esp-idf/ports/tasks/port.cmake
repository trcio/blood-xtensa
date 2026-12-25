include(${BLOOD_ESP_IDF_DIR}/idf/kernel.cmake)
# What C defines with these options only.
set(BLOOD_TASKS_WITHOUT)
macro(blood_tasks_need condition)
    if(NOT (${condition}))
        list(APPEND BLOOD_TASKS_WITHOUT ${ARGN})
    endif()
endmacro()
blood_tasks_need("NOT;CONFIG_FREERTOS_UNICORE" prvTakeKernelLock prvReleaseKernelLock xTaskIncrementTickOtherCores)
blood_tasks_need("CONFIG_FREERTOS_USE_TICKLESS_IDLE" vTaskStepTick eTaskConfirmSleepModeStatus)
blood_tasks_need("CONFIG_FREERTOS_USE_TIMERS" vTaskPlaceOnEventListRestricted xTimerCreateTimerTask)
blood_tasks_need("CONFIG_FREERTOS_USE_APPLICATION_TASK_TAG" vTaskSetApplicationTaskTag xTaskGetApplicationTaskTag
                 xTaskGetApplicationTaskTagFromISR xTaskCallApplicationTaskHook)
blood_tasks_need("CONFIG_FREERTOS_USE_TRACE_FACILITY" uxTaskGetSystemState vTaskGetInfo uxTaskGetTaskNumber vTaskSetTaskNumber)
blood_tasks_need("CONFIG_FREERTOS_USE_TRACE_FACILITY;AND;CONFIG_FREERTOS_USE_STATS_FORMATTING_FUNCTIONS" vTaskList)
blood_tasks_need("CONFIG_FREERTOS_GENERATE_RUN_TIME_STATS" ulTaskGetIdleRunTimeCounter ulTaskGetIdleRunTimePercent
                 ulTaskGetIdleRunTimeCounterForCore ulTaskGetIdleRunTimePercentForCore blood_tasks_run_time)
blood_tasks_need("CONFIG_FREERTOS_GENERATE_RUN_TIME_STATS;AND;CONFIG_FREERTOS_USE_TRACE_FACILITY;AND;CONFIG_FREERTOS_USE_STATS_FORMATTING_FUNCTIONS"
                 vTaskGetRunTimeStats)
blood_tasks_need("CONFIG_FREERTOS_THREAD_LOCAL_STORAGE_POINTERS" vTaskSetThreadLocalStoragePointer pvTaskGetThreadLocalStoragePointer)
blood_tasks_need("CONFIG_FREERTOS_TLSP_DELETION_CALLBACKS" vTaskSetThreadLocalStoragePointerAndDelCallback)
blood_tasks_need("CONFIG_SPIRAM" prvTaskCreateDynamicPinnedToCoreWithCaps)
blood_replace_kernel(tasks ${CMAKE_CURRENT_LIST_DIR}
                     CONFIG FREERTOS_NUMBER_OF_CORES FREERTOS_MAX_TASK_NAME_LEN FREERTOS_TASK_NOTIFICATION_ARRAY_ENTRIES
                            FREERTOS_THREAD_LOCAL_STORAGE_POINTERS FREERTOS_TLSP_DELETION_CALLBACKS FREERTOS_OPTIMIZED_SCHEDULER
                            FREERTOS_USE_TICKLESS_IDLE FREERTOS_IDLE_TIME_BEFORE_SLEEP FREERTOS_USE_TICK_HOOK FREERTOS_USE_IDLE_HOOK
                            FREERTOS_USE_TIMERS FREERTOS_USE_APPLICATION_TASK_TAG FREERTOS_GENERATE_RUN_TIME_STATS
                            FREERTOS_RUN_TIME_COUNTER_TYPE_U64 FREERTOS_RUN_TIME_STATS_USING_ESP_TIMER
                            FREERTOS_USE_STATS_FORMATTING_FUNCTIONS FREERTOS_VTASKLIST_INCLUDE_COREID
                            FREERTOS_CHECK_STACKOVERFLOW_PTRVAL FREERTOS_CHECK_STACKOVERFLOW_CANARY FREERTOS_WATCHPOINT_END_OF_STACK
                     WITHOUT ${BLOOD_TASKS_WITHOUT})
