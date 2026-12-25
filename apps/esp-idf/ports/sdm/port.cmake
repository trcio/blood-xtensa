blood_replace(COMPONENT esp_driver_sdm OBJECT sdm SOURCES sdm.c PACKAGE ${CMAKE_CURRENT_LIST_DIR}
              CONFIG PM_ENABLE SDM_CTRL_FUNC_IN_IRAM SDM_ENABLE_DEBUG_LOG
              ALIASES sdm_channel_set_duty=sdm_channel_set_pulse_density)
