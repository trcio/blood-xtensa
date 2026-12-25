if(NOT CONFIG_MBEDTLS_HARDWARE_SHA OR NOT CONFIG_IDF_TARGET_ESP32)
    message(STATUS "Blood: this app has no esp_sha256.c for the ESP32's engine, so esp_sha256 stays out")
    return()
endif()
blood_replace(COMPONENT mbedtls TARGET mbedcrypto OBJECT esp_sha256 SOURCES esp_sha256.c PACKAGE ${CMAKE_CURRENT_LIST_DIR}
              SHARED ${BLOOD_ESP_IDF_DIR}/ports/sha/engine.blood)
