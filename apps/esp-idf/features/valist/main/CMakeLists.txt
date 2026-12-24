# test_valist_blood.c stands for the Blood object, which blood_replace() puts here.
idf_component_register(SRCS "test_valist.c" "test_valist_blood.c" PRIV_REQUIRES unity heap WHOLE_ARCHIVE)
