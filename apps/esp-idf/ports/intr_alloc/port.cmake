# With SystemView, C runs every handler through a wrapper that records it, by macros of esp_app_trace's.
if(CONFIG_APPTRACE_SV_ENABLE)
    message(STATUS "Blood: intr_alloc.c stays C with CONFIG_APPTRACE_SV_ENABLE")
else()
    blood_replace(COMPONENT esp_hw_support OBJECT intr_alloc SOURCES intr_alloc.c PACKAGE ${CMAKE_CURRENT_LIST_DIR}
                  CONFIG FREERTOS_UNICORE FREERTOS_SMP)
endif()
