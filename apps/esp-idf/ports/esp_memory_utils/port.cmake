if(NOT CONFIG_FREERTOS_TASK_CREATE_ALLOW_EXT_MEM)
    set(without WITHOUT esp_stack_ptr_in_extram)
endif()
blood_replace(COMPONENT esp_hw_support OBJECT esp_memory_utils SOURCES esp_memory_utils.c PACKAGE ${CMAKE_CURRENT_LIST_DIR}
              CONFIG SPIRAM ${without})
unset(without)
