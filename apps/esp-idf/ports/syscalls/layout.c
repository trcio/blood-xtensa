/* The C types and constants syscalls.blood spells out, checked by the compiler that builds IDF. */
#include <errno.h>
#include <reent.h>
#include <stddef.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include "sdkconfig.h"

const int blood_console_port = CONFIG_ESP_CONSOLE_ROM_SERIAL_PORT_NUM;

_Static_assert(offsetof(struct _reent, _errno) == 0 && sizeof(((struct _reent *)0)->_errno) == 4, "struct _reent");
_Static_assert(sizeof(struct stat) == 88 && offsetof(struct stat, st_mode) == 4 && sizeof(mode_t) == 4 && S_IFCHR == 0x2000, "struct stat");
_Static_assert(STDIN_FILENO == 0 && STDOUT_FILENO == 1 && STDERR_FILENO == 2, "standard files");
_Static_assert(sizeof(size_t) == 4 && sizeof(ssize_t) == 4 && sizeof(off_t) == 4, "words");
_Static_assert(EBADF == 9 && EWOULDBLOCK == 11 && ENOSYS == 88, "error numbers");
