# What IDF's own tests of partitions and updates never reach: every way they fail. gcc's build of IDF's C passes every case, so they
# say what the C does. The faults go in below the code under test, by the linker's --wrap.
idf_component_register(SRCS test_main.c test_partition.c test_ota.c PRIV_REQUIRES unity app_update esp_partition spi_flash bootloader_support efuse WHOLE_ARCHIVE)
foreach(f esp_flash_erase_region esp_flash_write esp_flash_write_encrypted spi_flash_mmap esp_image_verify esp_flash_encryption_enabled esp_restart
        spi_flash_cache2phys esp_efuse_check_secure_version esp_efuse_update_secure_version)
    target_link_options(${COMPONENT_LIB} INTERFACE "-Wl,--wrap=${f}")
endforeach()
