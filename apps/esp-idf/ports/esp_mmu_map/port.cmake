if(CONFIG_APP_BUILD_TYPE_PURE_RAM_APP)
    message(STATUS "Blood: an app in RAM maps no flash, so esp_mmu_map stays out")
else()
    blood_replace(COMPONENT esp_mm OBJECT esp_mmu_map SOURCES esp_mmu_map.c PACKAGE ${CMAKE_CURRENT_LIST_DIR}
                  CONFIG MMU_PAGE_SIZE APP_BUILD_USE_FLASH_SECTIONS)
endif()
