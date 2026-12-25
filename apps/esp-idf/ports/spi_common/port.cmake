# A constructor stays in the object whether anything names it or not, so the file that has it comes in only with the option.
if(CONFIG_SPI_FLASH_SHARE_SPI1_BUS)
    set(share_spi1 SHARED ${CMAKE_CURRENT_LIST_DIR}/share_spi1/share_spi1.blood)
endif()
blood_replace(COMPONENT esp_driver_spi OBJECT spi_common SOURCES spi_common.c PACKAGE ${CMAKE_CURRENT_LIST_DIR}
              ${share_spi1}
              CONFIG PM_ENABLE SPI_MASTER_ISR_IN_IRAM SPI_SLAVE_ISR_IN_IRAM)
