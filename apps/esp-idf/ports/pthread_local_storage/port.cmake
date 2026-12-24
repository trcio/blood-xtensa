blood_replace(COMPONENT pthread OBJECT pthread_local_storage SOURCES pthread_local_storage.c PACKAGE ${CMAKE_CURRENT_LIST_DIR}
              CONFIG FREERTOS_TLSP_DELETION_CALLBACKS)
