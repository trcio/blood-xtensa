idf_component_register(SRCS "main.c" PRIV_REQUIRES mbedtls esp_driver_gptimer esp_timer heap EMBED_TXTFILES rsa_key.pem)
target_link_libraries(${COMPONENT_LIB} INTERFACE "-Wl,--wrap=heap_caps_calloc" "-Wl,--wrap=heap_caps_malloc_default")
target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-missing-field-initializers -Wno-deprecated-declarations)
