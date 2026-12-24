# test_weak_blood.c stands for the Blood objects, which blood_replace() puts here.
idf_component_register(SRCS "test_weak.c" "replaced.c" "test_weak_blood.c" PRIV_REQUIRES unity spi_flash elsewhere WHOLE_ARCHIVE)
