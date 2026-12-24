/* The C types and constants time.blood spells out, checked by the compiler that builds IDF. */
/* First, as in time.c: after <sys/time.h>, which has __rtems__ defined, CLK_TCK is a thousand times more. */
#include <time.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <sys/lock.h>
#include <sys/time.h>
#include <sys/times.h>
#include "freertos/FreeRTOS.h"

_Static_assert(sizeof(struct timeval) == 16 && sizeof(time_t) == 8 && offsetof(struct timeval, tv_usec) == 8 && sizeof(suseconds_t) == 4, "struct timeval");
_Static_assert(sizeof(struct timespec) == 16 && offsetof(struct timespec, tv_nsec) == 8 && sizeof(long) == 4, "struct timespec");
_Static_assert(offsetof(struct tms, tms_utime) == 0 && offsetof(struct tms, tms_stime) == 4 && offsetof(struct tms, tms_cutime) == 8 && offsetof(struct tms, tms_cstime) == 12, "struct tms");
_Static_assert(sizeof(clock_t) == 4 && sizeof(useconds_t) == 4 && sizeof(_lock_t) == 4, "words");
_Static_assert(portTICK_PERIOD_MS * CLK_TCK / 1000 == 1000 / CONFIG_FREERTOS_HZ && portTICK_PERIOD_MS == 1000 / CONFIG_FREERTOS_HZ, "ticks");
_Static_assert(CLOCK_REALTIME == 1 && CLOCK_MONOTONIC == 4 && INT_MAX / 1000000L - 1L == 2146 && EINVAL == 22, "constants");
