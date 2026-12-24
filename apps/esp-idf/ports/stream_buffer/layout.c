/* The C types and constants stream_buffer.blood spells out, checked by the compiler that builds IDF. The
 * structure itself is private to stream_buffer.c, which holds StaticStreamBuffer_t to its size. */
#include "kernel_layout.h"
#include "freertos/stream_buffer.h"

#if TRACE
_Static_assert(offsetof(StaticStreamBuffer_t, uxDummy4) == 32, "uxStreamBufferNumber");
#endif

_Static_assert(offsetof(StaticStreamBuffer_t, uxDummy1) == 0 && offsetof(StaticStreamBuffer_t, pvDummy2) == 16, "xTail to xTriggerLevelBytes, xTaskWaitingToReceive to pucBuffer");
_Static_assert(offsetof(StaticStreamBuffer_t, ucDummy3) == 28, "ucFlags");
_Static_assert(offsetof(StaticStreamBuffer_t, xDummyStreamBufferLock) == 32 + 4 * TRACE, "xStreamBufferLock");
_Static_assert(sizeof(StaticStreamBuffer_t) == 40 + 4 * TRACE, "StaticStreamBuffer_t");
_Static_assert(sizeof(configMESSAGE_BUFFER_LENGTH_TYPE) == 4 && configUSE_SB_COMPLETED_CALLBACK == 0, "FreeRTOS options");
_Static_assert(eNoAction == 0 && tskDEFAULT_INDEX_TO_NOTIFY == 0, "xTaskNotify's arguments");
