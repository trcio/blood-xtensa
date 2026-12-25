if(NOT CONFIG_ESP_TLS_USING_MBEDTLS)
    message(STATUS "Blood: transport_ssl knows esp-tls over mbedTLS only, so it stays out")
    return()
endif()
foreach(option MBEDTLS_HARDWARE_ECDSA_SIGN ESP_TLS_USE_DS_PERIPHERAL)
    if(CONFIG_${option})
        message(STATUS "Blood: transport_ssl has no code for CONFIG_${option}, which the ESP32 lacks, so it stays out")
        return()
    endif()
endforeach()
set(BLOOD_TRANSPORT_SSL_WITHOUT)
foreach(pair ESP_TLS_PSK_VERIFICATION=esp_transport_ssl_set_psk_key_hint MBEDTLS_SSL_ALPN=esp_transport_ssl_set_alpn_protocol
             ESP_TLS_USE_SECURE_ELEMENT=esp_transport_ssl_use_secure_element
             MBEDTLS_CERTIFICATE_BUNDLE=esp_transport_ssl_crt_bundle_attach
             ESP_TLS_CLIENT_SESSION_TICKETS=esp_transport_ssl_session_ticket_operation)
    string(REPLACE "=" ";" pair ${pair})
    list(GET pair 0 option)
    list(GET pair 1 name)
    if(NOT CONFIG_${option})
        list(APPEND BLOOD_TRANSPORT_SSL_WITHOUT ${name})
    endif()
endforeach()
blood_replace(COMPONENT tcp_transport OBJECT transport_ssl SOURCES transport_ssl.c PACKAGE ${CMAKE_CURRENT_LIST_DIR}
              SHARED ${BLOOD_ESP_IDF_DIR}/ports/transport_internal/item.blood ${BLOOD_ESP_IDF_DIR}/ports/esp_tls/sockets.blood ${BLOOD_ESP_IDF_DIR}/ports/esp_tls/config.blood
              CONFIG ESP_TLS_CLIENT_SESSION_TICKETS WITHOUT ${BLOOD_TRANSPORT_SSL_WITHOUT})
