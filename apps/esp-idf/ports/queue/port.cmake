include(${BLOOD_ESP_IDF_DIR}/idf/kernel.cmake)
blood_replace_kernel(queue ${CMAKE_CURRENT_LIST_DIR} CONFIG FREERTOS_QUEUE_REGISTRY_SIZE)
