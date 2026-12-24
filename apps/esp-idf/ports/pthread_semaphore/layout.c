/* The C types and constants pthread_semaphore.blood spells out, checked by the compiler that builds IDF. */
#include <errno.h>
#include <semaphore.h>
#include <stddef.h>
#include <time.h>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

_Static_assert(sizeof(sem_t) == 4 && sizeof(SemaphoreHandle_t) == 4 && SEM_VALUE_MAX == 0x7FFF, "sem_t");
_Static_assert(sizeof(struct timespec) == 16 && sizeof(time_t) == 8 && offsetof(struct timespec, tv_nsec) == 8, "struct timespec");
_Static_assert(CLOCK_REALTIME == 1, "clocks");
_Static_assert(EINVAL == 22 && ENOSPC == 28 && EAGAIN == 11 && ETIMEDOUT == 116, "error numbers");
_Static_assert(portMAX_DELAY == 0xffffffff && portTICK_PERIOD_MS == 1000 / CONFIG_FREERTOS_HZ, "ticks");
_Static_assert(semGIVE_BLOCK_TIME == 0 && queueSEND_TO_BACK == 0, "xSemaphoreGive");
