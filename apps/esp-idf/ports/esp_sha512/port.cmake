if(NOT CONFIG_MBEDTLS_HARDWARE_SHA OR NOT CONFIG_MBEDTLS_SHA512_C OR NOT CONFIG_IDF_TARGET_ESP32)
    message(STATUS "Blood: this app has no esp_sha512.c for the ESP32's engine, so esp_sha512 stays out")
    return()
endif()
blood_replace(COMPONENT mbedtls TARGET mbedcrypto OBJECT esp_sha512 SOURCES esp_sha512.c PACKAGE ${CMAKE_CURRENT_LIST_DIR}
              SHARED ${BLOOD_ESP_IDF_DIR}/ports/sha/engine.blood)
