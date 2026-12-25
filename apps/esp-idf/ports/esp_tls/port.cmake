if(NOT CONFIG_ESP_TLS_USING_MBEDTLS OR NOT CONFIG_LWIP_ENABLE)
    message(STATUS "Blood: esp_tls knows mbedTLS over lwIP only, so it stays out")
    return()
endif()
set(BLOOD_ESP_TLS_WITHOUT)
if(NOT CONFIG_ESP_TLS_CLIENT_SESSION_TICKETS)
    set(BLOOD_ESP_TLS_WITHOUT WITHOUT esp_tls_get_client_session esp_tls_free_client_session)
endif()
# config.blood, sockets.blood and tls.blood beside the port are its own too, and go in with it.
blood_replace(COMPONENT esp-tls OBJECT esp_tls SOURCES esp_tls.c PACKAGE ${CMAKE_CURRENT_LIST_DIR}
              CONFIG LWIP_IPV4 LWIP_IPV6 ESP_TLS_CLIENT_SESSION_TICKETS ESP_TLS_SERVER_SESSION_TICKETS ${BLOOD_ESP_TLS_WITHOUT})
