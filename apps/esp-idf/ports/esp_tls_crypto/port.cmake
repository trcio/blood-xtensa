if(NOT CONFIG_ESP_TLS_USING_MBEDTLS)
    message(STATUS "Blood: esp_tls_crypto knows mbedTLS only, so it stays out")
    return()
endif()
blood_replace(COMPONENT esp-tls OBJECT esp_tls_crypto SOURCES esp_tls_crypto.c PACKAGE ${CMAKE_CURRENT_LIST_DIR}
              CONFIG MBEDTLS_SHA1_C MBEDTLS_HARDWARE_SHA)
