if(NOT CONFIG_IDF_TARGET_ESP32)
    message(STATUS "Blood: esp_aes is for the ESP32's hardware, so it stays out")
    return()
endif()
blood_replace(COMPONENT mbedtls TARGET mbedcrypto OBJECT esp_aes SOURCES esp_aes.c PACKAGE ${CMAKE_CURRENT_LIST_DIR}
              SHARED ${BLOOD_ESP_IDF_DIR}/ports/sha/crypto_clock.blood)
