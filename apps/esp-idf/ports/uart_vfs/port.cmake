if(NOT CONFIG_VFS_SUPPORT_IO)
    message(STATUS "Blood: no uart_vfs.c without CONFIG_VFS_SUPPORT_IO, so uart_vfs stays out")
    return()
endif()
set(BLOOD_UART_VFS_WITHOUT)
if(NOT CONFIG_ESP_CONSOLE_UART)
    list(APPEND BLOOD_UART_VFS_WITHOUT esp_system_init_fn_init_vfs_uart __esp_system_init_fn_init_vfs_uart)
endif()
if(NOT CONFIG_VFS_SUPPORT_DIR)
    list(APPEND BLOOD_UART_VFS_WITHOUT blood_uart_vfs_dir blood_uart_vfs_access)
endif()
if(NOT CONFIG_VFS_SUPPORT_SELECT)
    list(APPEND BLOOD_UART_VFS_WITHOUT blood_uart_vfs_select blood_uart_vfs_start_select blood_uart_vfs_end_select
         select_notif_callback_isr blood_uart_vfs_selects)
endif()
if(NOT CONFIG_VFS_SUPPORT_TERMIOS)
    list(APPEND BLOOD_UART_VFS_WITHOUT blood_uart_vfs_termios blood_uart_vfs_tcsetattr blood_uart_vfs_tcgetattr
         blood_uart_vfs_tcdrain blood_uart_vfs_tcflush blood_uart_vfs_rates)
endif()
set(BLOOD_UART_VFS_ALIASES esp_vfs_dev_uart_register=uart_vfs_dev_register)
foreach(name set_rx_line_endings set_tx_line_endings port_set_rx_line_endings port_set_tx_line_endings use_nonblocking use_driver)
    list(APPEND BLOOD_UART_VFS_ALIASES esp_vfs_dev_uart_${name}=uart_vfs_dev_${name})
endforeach()
blood_replace(COMPONENT esp_driver_uart OBJECT uart_vfs SOURCES uart_vfs.c PACKAGE ${CMAKE_CURRENT_LIST_DIR}
              CONFIG VFS_SELECT_IN_RAM NEWLIB_STDOUT_LINE_ENDING_CRLF NEWLIB_STDOUT_LINE_ENDING_CR
                     NEWLIB_STDIN_LINE_ENDING_CRLF NEWLIB_STDIN_LINE_ENDING_CR
              WITHOUT ${BLOOD_UART_VFS_WITHOUT} ALIASES ${BLOOD_UART_VFS_ALIASES})
