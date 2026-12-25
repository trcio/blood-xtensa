if(NOT CONFIG_ESP_TLS_USING_MBEDTLS)
    message(STATUS "Blood: this app has no esp_tls_mbedtls.c, so esp_tls_mbedtls stays out")
    return()
endif()
foreach(option ESP_TLS_USE_SECURE_ELEMENT ESP_TLS_USE_DS_PERIPHERAL MBEDTLS_HARDWARE_ECDSA_SIGN)
    if(CONFIG_${option})
        message(STATUS "Blood: esp_tls_mbedtls has no code for CONFIG_${option}, so it stays out")
        return()
    endif()
endforeach()
# No export, but without a root of its own it goes when no code explains errors.
set(BLOOD_ESP_TLS_MBEDTLS_WITHOUT blood_tls_error_text)
if(NOT CONFIG_ESP_TLS_CLIENT_SESSION_TICKETS)
    list(APPEND BLOOD_ESP_TLS_MBEDTLS_WITHOUT esp_mbedtls_get_client_session esp_mbedtls_free_client_session)
endif()
if(NOT CONFIG_ESP_TLS_SERVER_SESSION_TICKETS)
    list(APPEND BLOOD_ESP_TLS_MBEDTLS_WITHOUT esp_mbedtls_server_session_ticket_ctx_init esp_mbedtls_server_session_ticket_ctx_free
         esp_mbedtls_server_session_ticket_write esp_mbedtls_server_session_ticket_parse)
endif()
blood_replace(COMPONENT esp-tls OBJECT esp_tls_mbedtls SOURCES esp_tls_mbedtls.c PACKAGE ${CMAKE_CURRENT_LIST_DIR}
              SHARED ${BLOOD_ESP_IDF_DIR}/ports/esp_tls/config.blood ${BLOOD_ESP_IDF_DIR}/ports/esp_tls/tls.blood
              CONFIG ESP_TLS_CLIENT_SESSION_TICKETS ESP_TLS_SERVER_SESSION_TICKETS ESP_TLS_SERVER_SESSION_TICKET_TIMEOUT
                     ESP_TLS_SERVER_CERT_SELECT_HOOK ESP_TLS_SERVER_MIN_AUTH_MODE_OPTIONAL ESP_TLS_PSK_VERIFICATION
                     ESP_TLS_SKIP_SERVER_CERT_VERIFY MBEDTLS_SSL_PROTO_TLS1_3 MBEDTLS_CLIENT_SSL_SESSION_TICKETS MBEDTLS_DEBUG
                     MBEDTLS_DEBUG_LEVEL MBEDTLS_SSL_RENEGOTIATION MBEDTLS_SSL_ALPN MBEDTLS_CERTIFICATE_BUNDLE
                     MBEDTLS_DYNAMIC_FREE_CA_CERT
              WITHOUT ${BLOOD_ESP_TLS_MBEDTLS_WITHOUT})
