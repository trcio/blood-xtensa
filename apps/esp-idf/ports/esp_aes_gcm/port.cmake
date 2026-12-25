if(NOT CONFIG_IDF_TARGET_ESP32 OR NOT CONFIG_MBEDTLS_HARDWARE_AES)
    message(STATUS "Blood: this app has no esp_aes_gcm.c for the ESP32, so esp_aes_gcm stays out")
    return()
endif()
blood_replace(COMPONENT mbedtls TARGET mbedcrypto OBJECT esp_aes_gcm SOURCES esp_aes_gcm.c PACKAGE ${CMAKE_CURRENT_LIST_DIR}
              CONFIG MBEDTLS_GCM_SUPPORT_NON_AES_CIPHER)
