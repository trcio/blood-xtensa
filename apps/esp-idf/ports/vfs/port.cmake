# What each option leaves out of vfs.c, and the newlib names it adds with each.
set(BLOOD_VFS_WITHOUT)
set(BLOOD_VFS_ALIASES esp_vfs_unregister_fs=esp_vfs_unregister esp_vfs_unregister_fs_with_id=esp_vfs_unregister_with_id)
if(CONFIG_VFS_SUPPORT_IO)
    list(APPEND BLOOD_VFS_ALIASES
         _open_r=esp_vfs_open _close_r=esp_vfs_close _read_r=esp_vfs_read _write_r=esp_vfs_write pread=esp_vfs_pread
         pwrite=esp_vfs_pwrite _lseek_r=esp_vfs_lseek _fcntl_r=esp_vfs_fcntl_r _fstat_r=esp_vfs_fstat fsync=esp_vfs_fsync
         ioctl=esp_vfs_ioctl)
endif()
set(BLOOD_VFS_DIR stat link unlink rename truncate ftruncate access utime rmdir mkdir opendir closedir readdir_r readdir telldir seekdir rewinddir)
foreach(name ${BLOOD_VFS_DIR})
    if(NOT CONFIG_VFS_SUPPORT_DIR)
        list(APPEND BLOOD_VFS_WITHOUT esp_vfs_${name})
    elseif(name MATCHES "^(stat|link|unlink|rename)$")
        list(APPEND BLOOD_VFS_ALIASES _${name}_r=esp_vfs_${name})
    else()
        list(APPEND BLOOD_VFS_ALIASES ${name}=esp_vfs_${name})
    endif()
endforeach()
if(CONFIG_VFS_SUPPORT_SELECT)
    list(APPEND BLOOD_VFS_ALIASES select=esp_vfs_select)
else()
    list(APPEND BLOOD_VFS_WITHOUT esp_vfs_select esp_vfs_select_triggered esp_vfs_select_triggered_isr)
endif()
set(BLOOD_VFS_RENAME)
if(CONFIG_VFS_SUPPORT_TERMIOS)
    set(BLOOD_VFS_RENAME RENAME blood_tcgetattr=tcgetattr blood_tcsetattr=tcsetattr)
else()
    list(APPEND BLOOD_VFS_WITHOUT blood_tcgetattr blood_tcsetattr tcdrain tcflush tcflow tcgetsid tcsendbreak)
endif()
blood_replace(COMPONENT vfs OBJECT vfs SOURCES vfs.c PACKAGE ${CMAKE_CURRENT_LIST_DIR}
              CONFIG VFS_SUPPORT_DIR VFS_SUPPORT_TERMIOS VFS_SUPPORT_SELECT VFS_SELECT_IN_RAM VFS_MAX_COUNT
                     VFS_SUPPRESS_SELECT_DEBUG_OUTPUT FREERTOS_HZ
              WITHOUT ${BLOOD_VFS_WITHOUT} ALIASES ${BLOOD_VFS_ALIASES} ${BLOOD_VFS_RENAME})
