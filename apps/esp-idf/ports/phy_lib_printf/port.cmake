if(NOT CONFIG_ESP_PHY_ENABLED)
    message(STATUS "Blood: this app has no radio library, so phy_lib_printf stays out")
    return()
endif()
# Not under the C file's name, which esp_wifi has one of too.
blood_replace(COMPONENT esp_phy OBJECT phy_lib_printf SOURCES lib_printf.c PACKAGE ${CMAKE_CURRENT_LIST_DIR}
              SHARED ${BLOOD_ESP_IDF_DIR}/ports/wifi_lib_printf/lib_line.blood)
