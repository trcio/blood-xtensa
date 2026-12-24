# test_section_blood.c stands for the Blood object, which blood_replace() puts here.
idf_component_register(SRCS "test_section.c" "gcc_section.c" "test_section_blood.c"
                       PRIV_REQUIRES unity esp_system esp_hw_support esp_rom spi_flash WHOLE_ARCHIVE)
