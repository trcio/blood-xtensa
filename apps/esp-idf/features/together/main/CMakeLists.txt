# test_together_blood.c stands for the Blood object, which blood_replace() puts here.
idf_component_register(SRCS "test_together.c" "test_together_blood.c"
                       PRIV_REQUIRES unity esp_hw_support spi_flash WHOLE_ARCHIVE)
