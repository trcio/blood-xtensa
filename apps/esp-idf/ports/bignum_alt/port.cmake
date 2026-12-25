if(NOT CONFIG_IDF_TARGET_ESP32 OR NOT CONFIG_MBEDTLS_HARDWARE_MPI)
    message(STATUS "Blood: bignum_alt is for the ESP32's hardware, so it stays out")
    return()
endif()
blood_replace(COMPONENT mbedtls TARGET mbedcrypto OBJECT bignum_alt SOURCES bignum_alt.c PACKAGE ${CMAKE_CURRENT_LIST_DIR}
              SHARED ${BLOOD_ESP_IDF_DIR}/ports/sha/crypto_clock.blood)
