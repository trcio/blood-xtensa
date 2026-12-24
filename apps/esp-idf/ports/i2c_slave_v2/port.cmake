# IDF builds one of its two slave drivers: this one with this option, and i2c_slave.c without.
if(CONFIG_I2C_ENABLE_SLAVE_DRIVER_VERSION_2)
    blood_replace(COMPONENT esp_driver_i2c OBJECT i2c_slave_v2 SOURCES i2c_slave_v2.c PACKAGE ${CMAKE_CURRENT_LIST_DIR}
                  CONFIG PM_ENABLE I2C_ISR_IRAM_SAFE I2C_ENABLE_DEBUG_LOG FREERTOS_HZ)
endif()
