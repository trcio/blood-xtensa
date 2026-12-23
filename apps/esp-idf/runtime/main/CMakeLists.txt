# test_runtime_blood.c stands for the Blood object, which blood_replace() puts here.
idf_component_register(SRCS "test_runtime.c" "test_runtime_blood.c" PRIV_REQUIRES unity heap esp_timer WHOLE_ARCHIVE)
