/* The C types and constants pthread_cond_var.blood spells out, checked by the compiler that builds IDF. The condition
   variable and the waiter are the C file's own structs, so nothing else reads them. */
#include <errno.h>
#include <pthread.h>
#include <stddef.h>
#include <sys/lock.h>
#include <sys/time.h>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "esp_log.h"

_Static_assert(sizeof(StaticSemaphore_t) <= 4 * 29, "StaticSemaphore_t");
_Static_assert(_Alignof(StaticSemaphore_t) == 4 && sizeof(_lock_t) == 4, "a waiter and a lock");
_Static_assert(sizeof(pthread_cond_t) == 4 && (unsigned)PTHREAD_COND_INITIALIZER == 0xffffffff, "pthread_cond_t");
_Static_assert(sizeof(struct timeval) == 16 && offsetof(struct timeval, tv_usec) == 8 && sizeof(suseconds_t) == 4, "struct timeval");
_Static_assert(sizeof(struct timespec) == 16 && sizeof(time_t) == 8 && offsetof(struct timespec, tv_nsec) == 8, "struct timespec");
_Static_assert(EINVAL == 22 && ENOMEM == 12 && EBUSY == 16 && ENOSYS == 88 && ETIMEDOUT == 116, "error numbers");
_Static_assert(portMAX_DELAY == 0xffffffff && portTICK_PERIOD_MS == 1000 / CONFIG_FREERTOS_HZ, "ticks");
_Static_assert(ESP_LOG_WARN == 2, "log levels");
