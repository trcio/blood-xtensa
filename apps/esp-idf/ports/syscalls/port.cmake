blood_replace(COMPONENT newlib OBJECT syscalls SOURCES syscalls.c PACKAGE ${CMAKE_CURRENT_LIST_DIR}
              CONFIG ESP_CONSOLE_NONE
              RENAME blood_raise=raise blood_exit=_exit)
