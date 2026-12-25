# test_shared_blood.c stands for the Blood object, which blood_replace() puts here.
idf_component_register(SRCS "test_shared.c" "left_out.c" "test_shared_blood.c" PRIV_REQUIRES unity spi_flash WHOLE_ARCHIVE)
