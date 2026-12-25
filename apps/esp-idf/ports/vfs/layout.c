/* The C types and constants vfs.blood spells out, checked by the compiler that builds IDF, and the table whose size the
 * configuration sets. */
#include <stddef.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/lock.h>
#include <sys/reent.h>
#include <sys/time.h>
#include "esp_log.h"
#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "esp_vfs.h"
#include "private_include/esp_vfs_private.h"

#define IS(name, value) _Static_assert((name) == (value), #name)
#define AT(type, field, offset) _Static_assert(offsetof(type, field) == (offset), #type "." #field)

/* s_vfs. */
#ifdef CONFIG_VFS_MAX_COUNT
const vfs_entry_t *blood_vfs_entries[CONFIG_VFS_MAX_COUNT];
_Static_assert(CONFIG_VFS_MAX_COUNT < 255, "an index is a byte, and 255 is none");
#else
const vfs_entry_t *blood_vfs_entries[1];
#endif

IS(sizeof(vfs_entry_t), 36); AT(vfs_entry_t, flags, 0); AT(vfs_entry_t, vfs, 4); AT(vfs_entry_t, path_prefix, 8);
AT(vfs_entry_t, path_prefix_len, 24); AT(vfs_entry_t, ctx, 28); AT(vfs_entry_t, offset, 32);
IS(ESP_VFS_PATH_MAX, 15); IS(ESP_VFS_FLAG_CONTEXT_PTR, 2); IS(ESP_VFS_FLAG_READONLY_FS, 4); IS(ESP_VFS_FLAG_STATIC, 8);

#ifdef CONFIG_VFS_SUPPORT_DIR
#define DIRS 1
IS(sizeof(esp_vfs_dir_ops_t), 64);
AT(esp_vfs_dir_ops_t, stat, 0); AT(esp_vfs_dir_ops_t, link, 4); AT(esp_vfs_dir_ops_t, unlink, 8); AT(esp_vfs_dir_ops_t, rename, 12);
AT(esp_vfs_dir_ops_t, opendir, 16); AT(esp_vfs_dir_ops_t, readdir, 20); AT(esp_vfs_dir_ops_t, readdir_r, 24);
AT(esp_vfs_dir_ops_t, telldir, 28); AT(esp_vfs_dir_ops_t, seekdir, 32); AT(esp_vfs_dir_ops_t, closedir, 36);
AT(esp_vfs_dir_ops_t, mkdir, 40); AT(esp_vfs_dir_ops_t, rmdir, 44); AT(esp_vfs_dir_ops_t, access, 48);
AT(esp_vfs_dir_ops_t, truncate, 52); AT(esp_vfs_dir_ops_t, ftruncate, 56); AT(esp_vfs_dir_ops_t, utime, 60);
AT(esp_vfs_t, stat, 36); AT(esp_vfs_t, link, 40); AT(esp_vfs_t, unlink, 44); AT(esp_vfs_t, rename, 48); AT(esp_vfs_t, opendir, 52);
AT(esp_vfs_t, readdir, 56); AT(esp_vfs_t, readdir_r, 60); AT(esp_vfs_t, telldir, 64); AT(esp_vfs_t, seekdir, 68);
AT(esp_vfs_t, closedir, 72); AT(esp_vfs_t, mkdir, 76); AT(esp_vfs_t, rmdir, 80);
AT(esp_vfs_t, access, 96); AT(esp_vfs_t, truncate, 100); AT(esp_vfs_t, ftruncate, 104); AT(esp_vfs_t, utime, 108);
AT(esp_vfs_fs_ops_t, dir, 44);
#else
#define DIRS 0
#endif
#define REST (36 + 48 * DIRS)
#define TERMIOS (REST + 12 + 16 * DIRS)
#ifdef CONFIG_VFS_SUPPORT_TERMIOS
#define TERMS 1
IS(sizeof(esp_vfs_termios_ops_t), 28);
AT(esp_vfs_termios_ops_t, tcsetattr, 0); AT(esp_vfs_termios_ops_t, tcgetattr, 4); AT(esp_vfs_termios_ops_t, tcdrain, 8);
AT(esp_vfs_termios_ops_t, tcflush, 12); AT(esp_vfs_termios_ops_t, tcflow, 16); AT(esp_vfs_termios_ops_t, tcgetsid, 20);
AT(esp_vfs_termios_ops_t, tcsendbreak, 24);
AT(esp_vfs_t, tcsetattr, TERMIOS); AT(esp_vfs_t, tcgetattr, TERMIOS + 4); AT(esp_vfs_t, tcdrain, TERMIOS + 8);
AT(esp_vfs_t, tcflush, TERMIOS + 12); AT(esp_vfs_t, tcflow, TERMIOS + 16); AT(esp_vfs_t, tcgetsid, TERMIOS + 20);
AT(esp_vfs_t, tcsendbreak, TERMIOS + 24);
AT(esp_vfs_fs_ops_t, termios, 44 + 4 * DIRS);
#else
#define TERMS 0
#endif
#define SELECT (TERMIOS + 28 * TERMS)
#ifdef CONFIG_VFS_SUPPORT_SELECT
#define SELECTS 1
IS(sizeof(esp_vfs_select_ops_t), 24);
AT(esp_vfs_select_ops_t, start_select, 0); AT(esp_vfs_select_ops_t, socket_select, 4); AT(esp_vfs_select_ops_t, stop_socket_select, 8);
AT(esp_vfs_select_ops_t, stop_socket_select_isr, 12); AT(esp_vfs_select_ops_t, get_socket_select_semaphore, 16);
AT(esp_vfs_select_ops_t, end_select, 20);
AT(esp_vfs_t, start_select, SELECT); AT(esp_vfs_t, socket_select, SELECT + 4); AT(esp_vfs_t, stop_socket_select, SELECT + 8);
AT(esp_vfs_t, stop_socket_select_isr, SELECT + 12); AT(esp_vfs_t, get_socket_select_semaphore, SELECT + 16);
AT(esp_vfs_t, end_select, SELECT + 20);
AT(esp_vfs_fs_ops_t, select, 44 + 4 * DIRS + 4 * TERMS);
#else
#define SELECTS 0
#endif
IS(sizeof(esp_vfs_t), SELECT + 24 * SELECTS); IS(sizeof(esp_vfs_fs_ops_t), 44 + 4 * (DIRS + TERMS + SELECTS));
AT(esp_vfs_t, flags, 0); AT(esp_vfs_t, write, 4); AT(esp_vfs_t, lseek, 8); AT(esp_vfs_t, read, 12); AT(esp_vfs_t, pread, 16);
AT(esp_vfs_t, pwrite, 20); AT(esp_vfs_t, open, 24); AT(esp_vfs_t, close, 28); AT(esp_vfs_t, fstat, 32);
AT(esp_vfs_t, fcntl, REST); AT(esp_vfs_t, ioctl, REST + 4); AT(esp_vfs_t, fsync, REST + 8);
AT(esp_vfs_fs_ops_t, write, 0); AT(esp_vfs_fs_ops_t, lseek, 4); AT(esp_vfs_fs_ops_t, read, 8); AT(esp_vfs_fs_ops_t, pread, 12);
AT(esp_vfs_fs_ops_t, pwrite, 16); AT(esp_vfs_fs_ops_t, open, 20); AT(esp_vfs_fs_ops_t, close, 24); AT(esp_vfs_fs_ops_t, fstat, 28);
AT(esp_vfs_fs_ops_t, fcntl, 32); AT(esp_vfs_fs_ops_t, ioctl, 36); AT(esp_vfs_fs_ops_t, fsync, 40);

IS(MAX_FDS, 64); IS(sizeof(fd_set), 8); IS(sizeof(_lock_t), 4); AT(struct _reent, _errno, 0);
AT(DIR, dd_vfs_idx, 0); IS(sizeof(((DIR *)0)->dd_vfs_idx), 2);
IS(sizeof(off_t), 4); IS(sizeof(mode_t), 4); IS(sizeof(ssize_t), 4); IS(sizeof(pid_t), 4);
AT(struct timeval, tv_sec, 0); AT(struct timeval, tv_usec, 8); IS(sizeof(((struct timeval *)0)->tv_usec), 4);
IS(sizeof(esp_vfs_select_sem_t), 8); AT(esp_vfs_select_sem_t, sem, 4);
IS(O_ACCMODE, 3); IS(O_RDONLY, 0);
IS(ENOENT, 2); IS(EINTR, 4); IS(EBADF, 9); IS(ENOMEM, 12); IS(EXDEV, 18); IS(EINVAL, 22); IS(EROFS, 30); IS(ENOSYS, 88);
IS(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT, 0x804); IS(MALLOC_CAP_DEFAULT, 0x1000);
IS(queueQUEUE_TYPE_BINARY_SEMAPHORE, 3); IS(portTICK_PERIOD_MS, 1000 / CONFIG_FREERTOS_HZ);
