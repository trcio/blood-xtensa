set(BLOOD_FLASH_WITHOUT)
if(NOT CONFIG_SPI_FLASH_ENABLE_COUNTERS)
    list(APPEND BLOOD_FLASH_WITHOUT esp_flash_get_counters esp_flash_reset_counters esp_flash_dump_counters spi_flash_get_counters
         spi_flash_reset_counters spi_flash_dump_counters blood_flash_counters)
endif()
if(NOT CONFIG_SPI_FLASH_VERIFY_WRITE)
    list(APPEND BLOOD_FLASH_WITHOUT blood_flash_verify blood_flash_cannot_verify)
endif()
if(NOT CONFIG_SPI_FLASH_LOG_FAILED_WRITE)
    list(APPEND BLOOD_FLASH_WITHOUT blood_flash_bad_write)
endif()
if(NOT CONFIG_SPI_FLASH_WARN_SETTING_ZERO_TO_ONE)
    list(APPEND BLOOD_FLASH_WITHOUT blood_flash_check_bits blood_flash_cannot_check blood_flash_not_erased blood_flash_sets_bits)
endif()
if(BLOOD_FLASH_WITHOUT)
    list(PREPEND BLOOD_FLASH_WITHOUT WITHOUT)
endif()
blood_replace(COMPONENT spi_flash OBJECT esp_flash_api SOURCES esp_flash_api.c PACKAGE ${CMAKE_CURRENT_LIST_DIR}
              CONFIG SPI_FLASH_WRITE_CHUNK_SIZE SPI_FLASH_ENABLE_COUNTERS SPI_FLASH_VERIFY_WRITE SPI_FLASH_LOG_FAILED_WRITE
                     SPI_FLASH_WARN_SETTING_ZERO_TO_ONE SPI_FLASH_DANGEROUS_WRITE_ABORTS SPI_FLASH_BYPASS_BLOCK_ERASE MMU_PAGE_SIZE
              ${BLOOD_FLASH_WITHOUT})
