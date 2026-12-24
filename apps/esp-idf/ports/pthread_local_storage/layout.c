/* The C types and constants pthread_local_storage.blood spells out, checked by the compiler that builds IDF. The lists'
   entries are the C file's own structs, so nothing else reads them. */
#include <errno.h>
#include <pthread.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#if (CONFIG_FREERTOS_THREAD_LOCAL_STORAGE_POINTERS < 1)
#error "CONFIG_FREERTOS_THREAD_LOCAL_STORAGE_POINTERS cannot be 0 for pthread TLS"
#endif

_Static_assert(sizeof(pthread_key_t) == 4 && sizeof(BaseType_t) == 4, "pthread_key_t");
_Static_assert(sizeof(portMUX_TYPE) == 8 && portMUX_FREE_VAL == 0xB33FFFFF, "portMUX_TYPE");
_Static_assert(ENOENT == 2 && ENOMEM == 12, "error numbers");
