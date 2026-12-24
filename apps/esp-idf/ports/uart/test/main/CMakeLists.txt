# What IDF's own tests of the UART driver never reach. gcc's build of IDF's C passes every case, so they say what the C does.
idf_component_register(SRCS test_uart.c PRIV_REQUIRES unity esp_driver_uart esp_driver_gpio esp_ringbuf WHOLE_ARCHIVE)
