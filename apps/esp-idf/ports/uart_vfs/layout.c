/* The C types, registers and constants uart_vfs.blood spells out, checked by the compiler that builds IDF, and the
 * driver's table, whose fields the configuration moves. */
#include <stddef.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/lock.h>
#include <sys/stat.h>
#include <sys/termios.h>
#include "sdkconfig.h"
#include "driver/uart.h"
#include "driver/uart_select.h"
#include "driver/uart_vfs.h"
#include "esp_heap_caps.h"
#include "esp_vfs.h"
#include "esp_private/startup_internal.h"
#include "soc/uart_reg.h"
#include "soc/uart_struct.h"

#define IS(name, value) _Static_assert((name) == (value), #name)
#define AT(type, field, offset) _Static_assert(offsetof(type, field) == (offset), #type "." #field)

/* s_vfs_uart. */
ssize_t blood_uart_vfs_write(int fd, const void *data, size_t size);
ssize_t blood_uart_vfs_read(int fd, void *data, size_t size);
int blood_uart_vfs_open(const char *path, int flags, int mode);
int blood_uart_vfs_close(int fd);
int blood_uart_vfs_fstat(int fd, struct stat *st);
int blood_uart_vfs_fcntl(int fd, int cmd, int arg);
int blood_uart_vfs_fsync(int fd);
#ifdef CONFIG_VFS_SUPPORT_DIR
extern const esp_vfs_dir_ops_t blood_uart_vfs_dir;
IS(sizeof(esp_vfs_dir_ops_t), 64); AT(esp_vfs_dir_ops_t, access, 48);
#endif
#ifdef CONFIG_VFS_SUPPORT_SELECT
extern const esp_vfs_select_ops_t blood_uart_vfs_select;
IS(sizeof(esp_vfs_select_ops_t), 24); AT(esp_vfs_select_ops_t, start_select, 0); AT(esp_vfs_select_ops_t, end_select, 20);
#endif
#ifdef CONFIG_VFS_SUPPORT_TERMIOS
extern const esp_vfs_termios_ops_t blood_uart_vfs_termios;
IS(sizeof(esp_vfs_termios_ops_t), 28); AT(esp_vfs_termios_ops_t, tcsetattr, 0); AT(esp_vfs_termios_ops_t, tcgetattr, 4);
AT(esp_vfs_termios_ops_t, tcdrain, 8); AT(esp_vfs_termios_ops_t, tcflush, 12);
#endif
const esp_vfs_fs_ops_t blood_uart_vfs_ops = {
    .write = blood_uart_vfs_write,
    .open = blood_uart_vfs_open,
    .fstat = blood_uart_vfs_fstat,
    .close = blood_uart_vfs_close,
    .read = blood_uart_vfs_read,
    .fcntl = blood_uart_vfs_fcntl,
    .fsync = blood_uart_vfs_fsync,
#ifdef CONFIG_VFS_SUPPORT_DIR
    .dir = &blood_uart_vfs_dir,
#endif
#ifdef CONFIG_VFS_SUPPORT_SELECT
    .select = &blood_uart_vfs_select,
#endif
#ifdef CONFIG_VFS_SUPPORT_TERMIOS
    .termios = &blood_uart_vfs_termios,
#endif
};

IS(SOC_UART_HP_NUM, 3); IS(ESP_LINE_ENDINGS_CRLF, 0); IS(ESP_LINE_ENDINGS_CR, 1); IS(ESP_LINE_ENDINGS_LF, 2); IS(sizeof(esp_line_endings_t), 4);
IS(UART_FIFO_REG(0), 0x3FF40000); IS(UART_FIFO_REG(1), 0x3FF50000); IS(UART_FIFO_REG(2), 0x3FF6E000);
IS(UART_FIFO_AHB_REG(0), 0x60000000); IS(UART_FIFO_AHB_REG(1), 0x60010000); IS(UART_FIFO_AHB_REG(2), 0x6002E000);
AT(uart_dev_t, status, 0x1C); AT(uart_dev_t, mem_rx_status, 0x60); IS(UART_RXFIFO_CNT_S, 0); IS(UART_RXFIFO_CNT_V, 255);
IS(UART_TXFIFO_CNT_S, 16); IS(UART_TXFIFO_CNT_V, 255); IS(SOC_UART_FIFO_LEN, 128);
IS(sizeof(_lock_t), 4); IS(sizeof(portMUX_TYPE), 8); IS(sizeof(fd_set), 8);
IS(sizeof(struct stat), 88); AT(struct stat, st_mode, 4); IS(sizeof(((struct stat *)0)->st_mode), 4); IS(S_IFCHR, 0x2000);
IS(F_GETFL, 3); IS(F_SETFL, 4); IS(O_RDWR, 2); IS(O_NONBLOCK, 0x4000); IS(F_OK, 0); IS(R_OK, 4); IS(W_OK, 2); IS(X_OK, 1);
IS(ENOENT, 2); IS(EBADF, 9); IS(EWOULDBLOCK, 11); IS(EACCES, 13); IS(EINVAL, 22); IS(ENOSYS, 88);
IS(UART_SELECT_READ_NOTIF, 0); IS(UART_SELECT_WRITE_NOTIF, 1); IS(UART_SELECT_ERROR_NOTIF, 2);
IS(sizeof(esp_vfs_select_sem_t), 8); AT(esp_vfs_select_sem_t, sem, 4);
IS(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT, 0x804); IS(MALLOC_CAP_DEFAULT, 0x1000); IS(ESP_VFS_FLAG_STATIC, 8);

IS(sizeof(struct termios), 28); AT(struct termios, c_iflag, 0); AT(struct termios, c_cflag, 4); AT(struct termios, c_ispeed, 20); AT(struct termios, c_ospeed, 24);
IS(IGNCR, 8); IS(ICRNL, 2); IS(CSIZE, 3); IS(CS5, 0); IS(CS6, 1); IS(CS7, 2); IS(CS8, 3); IS(CSTOPB, 4); IS(PARENB, 16); IS(PARODD, 32);
IS(CBAUD | CBAUDEX, 0x300); IS(BOTHER, 0x400); IS(TCSANOW, 0); IS(TCSADRAIN, 1); IS(TCSAFLUSH, 2); IS(TCIFLUSH, 0);
IS(UART_DATA_5_BITS, 0); IS(UART_DATA_6_BITS, 1); IS(UART_DATA_7_BITS, 2); IS(UART_DATA_8_BITS, 3); IS(sizeof(uart_word_length_t), 4);
IS(UART_STOP_BITS_1, 1); IS(UART_STOP_BITS_2, 3); IS(sizeof(uart_stop_bits_t), 4);
IS(UART_PARITY_DISABLE, 0); IS(UART_PARITY_EVEN, 2); IS(UART_PARITY_ODD, 3); IS(sizeof(uart_parity_t), 4);
/* The rows of blood_uart_vfs_rates. */
IS(B0, 0); IS(B50, 1); IS(B75, 2); IS(B110, 3); IS(B134, 4); IS(B150, 5); IS(B200, 6); IS(B300, 7); IS(B600, 8); IS(B1200, 9); IS(B1800, 10);
IS(B2400, 11); IS(B4800, 12); IS(B9600, 13); IS(B19200, 14); IS(B38400, 15); IS(B57600, 16); IS(B115200, 17); IS(B230400, 18); IS(B460800, 19);
IS(B500000, 20); IS(B576000, 21); IS(B921600, 22); IS(B1000000, 23); IS(B1152000, 24); IS(B1500000, 25); IS(B2000000, 26); IS(B2500000, 27);
IS(B3000000, 28); IS(B3500000, 29); IS(B4000000, 30);

AT(esp_system_init_fn_t, fn, 0); AT(esp_system_init_fn_t, cores, 4); AT(esp_system_init_fn_t, stage, 6); IS(sizeof(esp_system_init_fn_t), 8);
IS(ESP_SYSTEM_INIT_STAGE_CORE, 0);
