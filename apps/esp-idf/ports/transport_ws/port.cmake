if(NOT CONFIG_WS_TRANSPORT)
    message(STATUS "Blood: this app has no transport_ws.c, so transport_ws stays out")
    return()
endif()
blood_replace(COMPONENT tcp_transport OBJECT transport_ws SOURCES transport_ws.c PACKAGE ${CMAKE_CURRENT_LIST_DIR}
              SHARED ${BLOOD_ESP_IDF_DIR}/ports/transport_internal/item.blood ${BLOOD_ESP_IDF_DIR}/ports/esp_tls/sockets.blood CONFIG WS_BUFFER_SIZE WS_DYNAMIC_BUFFER)
