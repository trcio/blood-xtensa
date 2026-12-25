if(NOT CONFIG_ESP_SYSTEM_BROWNOUT_INTR)
    set(without WITHOUT blood_brownout_isr blood_brownout_tag blood_brownout_line)
endif()
blood_replace(COMPONENT esp_system OBJECT brownout SOURCES brownout.c PACKAGE ${CMAKE_CURRENT_LIST_DIR}
              CONFIG ESP_SYSTEM_BROWNOUT_INTR ESP_BROWNOUT_DET_LVL SPI_FLASH_BROWNOUT_RESET ${without})
unset(without)
