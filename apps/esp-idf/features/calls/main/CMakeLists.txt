# far_blood.c stands for the Blood object, which blood_replace() puts here.
idf_component_register(SRCS "test_calls.c" "far.c" "far_blood.c" PRIV_REQUIRES near unity spi_flash WHOLE_ARCHIVE)
