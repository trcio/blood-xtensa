# What IDF's own tests of these files never reach. gcc's build of IDF's C passes every case, so they say what the C does.
idf_component_register(SRCS test_system.c PRIV_INCLUDE_DIRS $ENV{IDF_PATH}/components/esp_event/private_include
                       REQUIRES unity esp_event esp_system esp_hw_support esp_timer WHOLE_ARCHIVE)
