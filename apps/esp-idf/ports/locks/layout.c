/* The C constants locks.blood spells out, checked by the compiler that builds IDF, and the two mutexes behind newlib's
   nine locks: one object with several names is beyond Blood's @c_static. */
#include <sys/lock.h>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "esp_rom_caps.h"

#if !CONFIG_IDF_TARGET_ESP32 || ESP_ROM_HAS_RETARGETABLE_LOCKING
#error "locks.blood knows the newlib in the ESP32's ROM only"
#endif

StaticSemaphore_t blood_common_mutex;
StaticSemaphore_t blood_common_recursive_mutex;

extern StaticSemaphore_t __attribute__((alias("blood_common_recursive_mutex"))) __lock___sinit_recursive_mutex;
extern StaticSemaphore_t __attribute__((alias("blood_common_recursive_mutex"))) __lock___malloc_recursive_mutex;
extern StaticSemaphore_t __attribute__((alias("blood_common_recursive_mutex"))) __lock___env_recursive_mutex;
extern StaticSemaphore_t __attribute__((alias("blood_common_recursive_mutex"))) __lock___sfp_recursive_mutex;
extern StaticSemaphore_t __attribute__((alias("blood_common_recursive_mutex"))) __lock___atexit_recursive_mutex;
extern StaticSemaphore_t __attribute__((alias("blood_common_mutex"))) __lock___at_quick_exit_mutex;
extern StaticSemaphore_t __attribute__((alias("blood_common_mutex"))) __lock___tz_mutex;
extern StaticSemaphore_t __attribute__((alias("blood_common_mutex"))) __lock___dd_hash_mutex;
extern StaticSemaphore_t __attribute__((alias("blood_common_mutex"))) __lock___arc4random_mutex;

_Static_assert(sizeof(struct __lock) >= sizeof(StaticSemaphore_t), "Incorrect size of struct __lock");
_Static_assert(configSUPPORT_STATIC_ALLOCATION, "FreeRTOS should be configured with static allocation support");
_Static_assert(INCLUDE_xSemaphoreGetMutexHolder == 1, "xSemaphoreGetMutexHolder");
_Static_assert(sizeof(_lock_t) == 4 && sizeof(_LOCK_T) == 4 && sizeof(SemaphoreHandle_t) == 4, "a lock is one word");
_Static_assert(sizeof(portMUX_TYPE) == 8 && portMUX_FREE_VAL == 0xB33FFFFF, "portMUX_TYPE");
_Static_assert(taskSCHEDULER_NOT_STARTED == 1 && portMAX_DELAY == 0xffffffff && PS_INTLEVEL_MASK == 15, "FreeRTOS constants");
_Static_assert(queueQUEUE_TYPE_MUTEX == 1 && queueQUEUE_TYPE_RECURSIVE_MUTEX == 4, "mutexes");
