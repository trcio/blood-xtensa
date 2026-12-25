if(NOT CONFIG_MBEDTLS_HARDWARE_SHA OR NOT CONFIG_MBEDTLS_SHA1_C OR NOT CONFIG_IDF_TARGET_ESP32)
    message(STATUS "Blood: this app has no esp_sha1.c for the ESP32's engine, so esp_sha1 stays out")
    return()
endif()
blood_replace(COMPONENT mbedtls TARGET mbedcrypto OBJECT esp_sha1 SOURCES esp_sha1.c PACKAGE ${CMAKE_CURRENT_LIST_DIR}
              SHARED ${BLOOD_ESP_IDF_DIR}/ports/sha/engine.blood)
