if(NOT CONFIG_ESP_WIFI_ENABLED)
    message(STATUS "Blood: this app has no Wi-Fi library, so wifi_lib_printf stays out")
    return()
endif()
# Not under the C file's name, which esp_phy has one of too.
blood_replace(COMPONENT esp_wifi OBJECT wifi_lib_printf SOURCES lib_printf.c PACKAGE ${CMAKE_CURRENT_LIST_DIR})
