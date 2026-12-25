file(GLOB pems RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} certs/*.pem)
idf_component_register(SRCS "main.c" "support.c" "test_tls.c" "test_transport.c" "test_ws.c"
                       PRIV_INCLUDE_DIRS "$ENV{IDF_PATH}/components/tcp_transport/private_include"
                       PRIV_REQUIRES tcp_transport esp-tls mbedtls lwip esp_netif esp_event esp_timer heap
                       EMBED_TXTFILES ${pems} EMBED_FILES certs/ca.der)
foreach(name heap_caps_malloc_default heap_caps_calloc getrandom lwip_getaddrinfo lwip_socket lwip_connect lwip_setsockopt lwip_getsockopt select fcntl)
    target_link_libraries(${COMPONENT_LIB} INTERFACE "-Wl,--wrap=${name}")
endforeach()
target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-missing-field-initializers)
