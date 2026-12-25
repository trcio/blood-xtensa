if(NOT CONFIG_ESP_PHY_ENABLED OR NOT CONFIG_IDF_TARGET_ESP32)
    message(STATUS "Blood: phy_init is for the ESP32's radio, so it stays out")
    return()
endif()
if(CONFIG_MAC_BB_PD OR CONFIG_ESP_PHY_ENABLE_USB)
    message(STATUS "Blood: phy_init has no code for what the ESP32's radio lacks, so it stays out")
    return()
endif()
set(BLOOD_PHY_INIT_WITHOUT)
if(NOT CONFIG_ESP_PHY_RECORD_USED_TIME)
    list(APPEND BLOOD_PHY_INIT_WITHOUT phy_query_used_time phy_clear_used_time blood_phy_used)
endif()
if(NOT CONFIG_ESP_PHY_MULTIPLE_INIT_DATA_BIN)
    list(APPEND BLOOD_PHY_INIT_WITHOUT esp_phy_update_init_data blood_phy_countries blood_phy_rule_names blood_phy_rules)
endif()
blood_replace(COMPONENT esp_phy OBJECT phy_init SOURCES phy_init.c PACKAGE ${CMAKE_CURRENT_LIST_DIR}
              ALIASES esp_wifi_power_domain_on=esp_wifi_bt_power_domain_on esp_wifi_power_domain_off=esp_wifi_bt_power_domain_off
              CONFIG ESP_PHY_INIT_DATA_IN_PARTITION ESP_PHY_DEFAULT_INIT_IF_INVALID ESP_PHY_MULTIPLE_INIT_DATA_BIN ESP_PHY_MULTIPLE_INIT_DATA_BIN_EMBED
                     ESP_PHY_INIT_DATA_ERROR ESP_PHY_CALIBRATION_AND_DATA_STORAGE ESP_PHY_CALIBRATION_MODE ESP_PHY_RECORD_USED_TIME
                     ESP_PHY_REDUCE_TX_POWER ESP_PHY_MAX_TX_POWER ESP_PHY_IMPROVE_RX_11B
              WITHOUT ${BLOOD_PHY_INIT_WITHOUT})
