/* The C types and constants pthread_rwlock.blood spells out, checked by the compiler that builds IDF. The struct is the C
   file's own, so nothing else reads it. */
#include <errno.h>
#include <pthread.h>
#include "esp_log.h"

_Static_assert(sizeof(pthread_rwlock_t) == 4 && sizeof(pthread_cond_t) == 4 && sizeof(pthread_mutex_t) == 4, "handles");
_Static_assert((unsigned)PTHREAD_RWLOCK_INITIALIZER == 0xffffffff, "PTHREAD_RWLOCK_INITIALIZER");
_Static_assert(EINVAL == 22 && ENOSYS == 88 && ENOMEM == 12 && EBUSY == 16, "error numbers");
_Static_assert(ESP_LOG_VERBOSE == 5, "log levels");
