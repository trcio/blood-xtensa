# What IDF's own tests of pthread and newlib never reach: IDF's C++ cases, which its test app leaves out of its CMakeLists.txt,
# and cases of ours. gcc's build of IDF's C passes them all, so they say what the C does.
set(theirs $ENV{IDF_PATH}/components/pthread/test_apps/pthread_unity_tests/main)
idf_component_register(SRCS ${theirs}/test_app_main.c ${theirs}/test_cxx_cond_var.cpp ${theirs}/test_cxx_std_future.cpp test_libc.c
                       REQUIRES pthread unity esp_timer test_utils esp_system esp_driver_gptimer spi_flash heap WHOLE_ARCHIVE)
target_compile_options(${COMPONENT_LIB} PRIVATE -fno-builtin)
# So that a case can see each byte syscalls.c hands to ROM, and give it bytes to read.
target_link_options(${COMPONENT_LIB} INTERFACE "-Wl,--wrap=esp_rom_output_tx_one_char,--wrap=esp_rom_output_rx_one_char")
