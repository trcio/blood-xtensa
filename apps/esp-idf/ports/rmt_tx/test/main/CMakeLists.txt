# What IDF's own tests of the RMT driver never reach. gcc's build of IDF's C passes every case, so they say what the C does.
idf_component_register(SRCS test_app_main.c test_rmt.c
                       PRIV_REQUIRES unity esp_driver_rmt esp_driver_gpio esp_timer esp_pm esp_mm WHOLE_ARCHIVE)
# The encoders are tested on a channel the test makes itself, in ordinary memory.
idf_component_get_property(rmt esp_driver_rmt COMPONENT_DIR)
target_include_directories(${COMPONENT_LIB} PRIVATE ${rmt}/src)
