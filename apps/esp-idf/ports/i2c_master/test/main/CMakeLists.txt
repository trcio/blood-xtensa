# IDF's own tests of one board never get an answer on the bus. Here the chip's two ports talk to each other. gcc's build
# of IDF's C passes every case, so they say what the C does.
idf_component_register(SRCS test_i2c.c PRIV_REQUIRES unity esp_driver_i2c esp_driver_gpio esp_timer esp_rom WHOLE_ARCHIVE)
