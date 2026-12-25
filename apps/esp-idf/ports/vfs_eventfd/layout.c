/* The C types and constants vfs_eventfd.blood spells out, checked by the compiler that builds IDF. The two structures
 * are private to vfs_eventfd.c, so nothing here can hold them to theirs. */
#include <stddef.h>
#include <errno.h>
#include <sys/lock.h>
#include "esp_vfs.h"
#include "esp_vfs_eventfd.h"

#define IS(name, value) _Static_assert((name) == (value), #name)
#define AT(type, field, offset) _Static_assert(offsetof(type, field) == (offset), #type "." #field)
AT(esp_vfs_t, flags, 0); AT(esp_vfs_t, write, 4); AT(esp_vfs_t, read, 12); AT(esp_vfs_t, close, 28);
#ifdef CONFIG_VFS_SUPPORT_DIR
#define DIRS 1
#else
#define DIRS 0
#endif
#ifdef CONFIG_VFS_SUPPORT_TERMIOS
#define TERMS 1
#else
#define TERMS 0
#endif
#define SELECT (48 + 64 * DIRS + 28 * TERMS)
#ifdef CONFIG_VFS_SUPPORT_SELECT
AT(esp_vfs_t, start_select, SELECT); AT(esp_vfs_t, end_select, SELECT + 20);
IS(sizeof(esp_vfs_t), SELECT + 24);
#else
IS(sizeof(esp_vfs_t), SELECT);
#endif
_Static_assert(sizeof(esp_vfs_t) <= 41 * 4, "the table register() makes");
IS(ESP_VFS_FLAG_DEFAULT, 1); IS(sizeof(esp_vfs_eventfd_config_t), 4); IS(EFD_SUPPORT_ISR, 16); IS(MAX_FDS, 64);
IS(sizeof(esp_vfs_select_sem_t), 8); AT(esp_vfs_select_sem_t, sem, 4); IS(sizeof(fd_set), 8); IS(sizeof(_lock_t), 4);
IS(sizeof(portMUX_TYPE), 8);
IS(EIO, 5); IS(EBADF, 9); IS(ENOMEM, 12); IS(EACCES, 13); IS(EINVAL, 22);
