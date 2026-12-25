if(NOT CONFIG_IDF_TARGET_ESP32 OR NOT CONFIG_MBEDTLS_HARDWARE_MPI)
    message(STATUS "Blood: esp_bignum is for the ESP32's hardware, so it stays out")
    return()
endif()
blood_replace(COMPONENT mbedtls TARGET mbedcrypto OBJECT esp_bignum SOURCES esp_bignum.c PACKAGE ${CMAKE_CURRENT_LIST_DIR}
              SHARED ${BLOOD_ESP_IDF_DIR}/ports/bignum_alt/mpi.blood CONFIG MBEDTLS_LARGE_KEY_SOFTWARE_MPI)
