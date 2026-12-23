/* The C types ringbuf.blood addresses by offset, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "freertos/FreeRTOS.h"
#include "freertos/list.h"
#include "freertos/task.h"
#include "freertos/ringbuf.h"

#ifdef CONFIG_FREERTOS_USE_LIST_DATA_INTEGRITY_CHECK_BYTES
#define GUARDS 1
#else
#define GUARDS 0
#endif
#define LIST_BYTES (20 + 12 * GUARDS)

_Static_assert(sizeof(StaticRingbuffer_t) == 72 + 2 * LIST_BYTES, "a ring buffer is 18 words and two lists");
_Static_assert(offsetof(StaticRingbuffer_t, xDummy5) == 60, "xTasksWaitingToSend");
_Static_assert(offsetof(StaticRingbuffer_t, pvDummy6) == 60 + 2 * LIST_BYTES, "xQueueSet");
_Static_assert(offsetof(StaticRingbuffer_t, muxDummy) == 64 + 2 * LIST_BYTES, "mux");
_Static_assert(sizeof(List_t) == LIST_BYTES && offsetof(List_t, uxNumberOfItems) == 4 * GUARDS, "List_t");
_Static_assert(sizeof(TimeOut_t) == 8, "TimeOut_t");
_Static_assert(sizeof(portMUX_TYPE) == 8 && offsetof(portMUX_TYPE, count) == 4, "portMUX_TYPE");
_Static_assert(RINGBUF_TYPE_NOSPLIT == 0 && RINGBUF_TYPE_ALLOWSPLIT == 1 && RINGBUF_TYPE_BYTEBUF == 2, "RingbufferType_t");
_Static_assert(portMUX_FREE_VAL == 0xB33FFFFF && queueSEND_TO_BACK == 0, "FreeRTOS constants");
