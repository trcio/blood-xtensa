/* The C types and constants pthread.blood spells out, checked by the compiler that builds IDF. The records of threads and
   mutexes are the C file's own structs, so nothing else reads them. */
#include <errno.h>
#include <pthread.h>
#include <stddef.h>
#include <sys/lock.h>
#include <time.h>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "esp_err.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_pthread.h"

const char blood_pthread_default_name[] = CONFIG_PTHREAD_TASK_NAME_DEFAULT;

_Static_assert(sizeof(esp_pthread_cfg_t) == 24 && sizeof(bool) == 1, "esp_pthread_cfg_t");
_Static_assert(offsetof(esp_pthread_cfg_t, stack_size) == 0 && offsetof(esp_pthread_cfg_t, prio) == 4, "esp_pthread_cfg_t");
_Static_assert(offsetof(esp_pthread_cfg_t, inherit_cfg) == 8 && offsetof(esp_pthread_cfg_t, thread_name) == 12, "esp_pthread_cfg_t");
_Static_assert(offsetof(esp_pthread_cfg_t, pin_to_core) == 16 && offsetof(esp_pthread_cfg_t, stack_alloc_caps) == 20, "esp_pthread_cfg_t");
_Static_assert(sizeof(pthread_attr_t) == 32 && offsetof(pthread_attr_t, stacksize) == 8 && offsetof(pthread_attr_t, detachstate) == 28, "pthread_attr_t");
_Static_assert(PTHREAD_CREATE_DETACHED == 0 && PTHREAD_CREATE_JOINABLE == 1 && PTHREAD_STACK_MIN == CONFIG_PTHREAD_STACK_MIN, "attributes");
_Static_assert(sizeof(pthread_mutexattr_t) == 12 && offsetof(pthread_mutexattr_t, is_initialized) == 0 && offsetof(pthread_mutexattr_t, type) == 4, "pthread_mutexattr_t");
_Static_assert(PTHREAD_MUTEX_NORMAL == 0 && PTHREAD_MUTEX_RECURSIVE == 1 && PTHREAD_MUTEX_ERRORCHECK == 2, "mutex types");
_Static_assert(offsetof(pthread_once_t, is_initialized) == 0 && offsetof(pthread_once_t, init_executed) == 4, "pthread_once_t");
_Static_assert(sizeof(pthread_t) == 4 && sizeof(pthread_mutex_t) == 4 && (unsigned)PTHREAD_MUTEX_INITIALIZER == 0xffffffff, "handles");
_Static_assert(sizeof(_lock_t) == 4 && sizeof(pthread_key_t) == 4, "the file's own state");
_Static_assert(sizeof(struct timespec) == 16 && sizeof(time_t) == 8 && offsetof(struct timespec, tv_nsec) == 8 && CLOCK_REALTIME == 1, "struct timespec");
_Static_assert(sizeof(portMUX_TYPE) == 8 && portMUX_FREE_VAL == 0xB33FFFFF, "portMUX_TYPE");
#if CONFIG_FREERTOS_SMP
#define ANY_CORE 0xffffffff
#else
#define ANY_CORE 0x7fffffff
#endif
_Static_assert(sizeof(StackType_t) == 1 && configMAX_PRIORITIES == 25 && (unsigned)tskNO_AFFINITY == ANY_CORE, "tasks");
#if CONFIG_PTHREAD_DEFAULT_CORE_0
_Static_assert(CONFIG_PTHREAD_TASK_CORE_DEFAULT == 0, "the default core");
#elif CONFIG_PTHREAD_DEFAULT_CORE_1
_Static_assert(CONFIG_PTHREAD_TASK_CORE_DEFAULT == 1, "the default core");
#else
_Static_assert(CONFIG_PTHREAD_TASK_CORE_DEFAULT == -1, "the default core");
#endif
_Static_assert(tskDEFAULT_INDEX_TO_NOTIFY == 0 && eNoAction == 0 && pdPASS == 1 && errCOULD_NOT_ALLOCATE_REQUIRED_MEMORY == -1, "FreeRTOS constants");
_Static_assert(portMAX_DELAY == 0xffffffff && portTICK_PERIOD_MS == 1000 / CONFIG_FREERTOS_HZ, "ticks");
_Static_assert(queueQUEUE_TYPE_MUTEX == 1 && queueQUEUE_TYPE_RECURSIVE_MUTEX == 4, "mutexes");
_Static_assert(MALLOC_CAP_8BIT == 4 && MALLOC_CAP_INTERNAL == 2048, "heap");
_Static_assert(ESP_ERR_NO_MEM == 0x101 && ESP_ERR_INVALID_ARG == 0x102 && ESP_ERR_NOT_FOUND == 0x105, "esp_err_t");
_Static_assert(EPERM == 1 && ESRCH == 3 && EAGAIN == 11 && ENOMEM == 12 && EBUSY == 16 && EINVAL == 22 && EDEADLK == 45 && ENOSYS == 88 && ETIMEDOUT == 116, "error numbers");
_Static_assert(ESP_LOG_ERROR == 1 && ESP_LOG_DEBUG == 4 && ESP_LOG_VERBOSE == 5, "log levels");
