/* The C types and constants queue.blood spells out, checked by the compiler that builds IDF. The structure
 * itself is private to queue.c, which holds StaticQueue_t to its size. */
#include "kernel_layout.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"

#if configQUEUE_REGISTRY_SIZE > 0
/* C's own table, under its own name, which debuggers look for. */
struct {
    const char *pcQueueName;
    QueueHandle_t xHandle;
} xQueueRegistry[configQUEUE_REGISTRY_SIZE];
_Static_assert(sizeof(xQueueRegistry) == 8 * CONFIG_FREERTOS_QUEUE_REGISTRY_SIZE, "xQueueRegistry");
#endif

#define COUNT (16 + 2 * LIST_BYTES)
_Static_assert(offsetof(StaticQueue_t, pvDummy1) == 0 && offsetof(StaticQueue_t, u) == 12, "pcHead, pcWriteTo and the union");
_Static_assert(offsetof(StaticQueue_t, xDummy3) == 16 && offsetof(StaticQueue_t, uxDummy4) == COUNT, "xTasksWaitingToSend, xTasksWaitingToReceive, uxMessagesWaiting");
/* The locks, which only a build for one core has in Queue_t, and ucStaticallyAllocated. */
_Static_assert(offsetof(StaticQueue_t, ucDummy5) == COUNT + 12 && offsetof(StaticQueue_t, ucDummy6) == COUNT + 14, "cRxLock, cTxLock");
_Static_assert(offsetof(StaticQueue_t, pvDummy7) == COUNT + 16, "pxQueueSetContainer");
#if TRACE
_Static_assert(offsetof(StaticQueue_t, uxDummy8) == COUNT + 20 && offsetof(StaticQueue_t, ucDummy9) == COUNT + 24, "uxQueueNumber, ucQueueType");
#endif
_Static_assert(offsetof(StaticQueue_t, xDummyQueueLock) == COUNT + 20 + 8 * TRACE, "xQueueLock");
_Static_assert(queueSEND_TO_BACK == 0 && queueSEND_TO_FRONT == 1 && queueOVERWRITE == 2, "positions");
_Static_assert(queueQUEUE_TYPE_BASE == 0 && queueQUEUE_TYPE_COUNTING_SEMAPHORE == 2, "queue types");
_Static_assert(configMAX_PRIORITIES == 25 && tskIDLE_PRIORITY == 0 && errQUEUE_FULL == 0 && errQUEUE_EMPTY == 0, "FreeRTOS constants");
