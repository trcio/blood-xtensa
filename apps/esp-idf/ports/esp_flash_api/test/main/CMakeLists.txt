# The flash driver against a chip that isn't there: every call it makes, and what it does when any one of them fails.
idf_component_register(SRCS test_flash.c PRIV_REQUIRES unity spi_flash esp_partition WHOLE_ARCHIVE)
