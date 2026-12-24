/* The C types and constants timers.blood spells out, checked by the compiler that builds IDF. The timer's
 * structure is private to timers.c, which holds StaticTimer_t to its size, and so is the queue's message. */
#include "kernel_layout.h"
#include "freertos/timers.h"

/* The task's name is a string in sdkconfig, which only numbers leave for Blood. */
const char blood_timer_task_name[] = configTIMER_SERVICE_TASK_NAME;

/* C's xActiveTimerList1 and 2, xStaticTimerQueue and ucStaticTimerQueueStorage. */
struct {
    List_t lists[2];
    StaticQueue_t queue;
    uint8_t storage[configTIMER_QUEUE_LENGTH * 16];
} blood_timer_memory;
_Static_assert(offsetof(__typeof__(blood_timer_memory), queue) == 2 * LIST_BYTES, "queue");
_Static_assert(offsetof(__typeof__(blood_timer_memory), storage) == 2 * LIST_BYTES + sizeof(StaticQueue_t), "storage");

_Static_assert(offsetof(StaticTimer_t, pvDummy1) == 0 && offsetof(StaticTimer_t, xDummy2) == 4, "pcTimerName, xTimerListItem");
_Static_assert(offsetof(StaticTimer_t, xDummy3) == 4 + ITEM_BYTES && offsetof(StaticTimer_t, pvDummy5) == 8 + ITEM_BYTES, "xTimerPeriodInTicks, pvTimerID");
_Static_assert(offsetof(StaticTimer_t, pvDummy6) == 12 + ITEM_BYTES, "pxCallbackFunction");
#if TRACE
_Static_assert(offsetof(StaticTimer_t, uxDummy7) == 16 + ITEM_BYTES, "uxTimerNumber");
#endif
_Static_assert(offsetof(StaticTimer_t, ucDummy8) == 16 + ITEM_BYTES + 4 * TRACE && sizeof(StaticTimer_t) == 20 + ITEM_BYTES + 4 * TRACE, "ucStatus");
_Static_assert(offsetof(ListItem_t, pvOwner) == 12 + 4 * GUARDS, "pvOwner");
_Static_assert(tmrCOMMAND_EXECUTE_CALLBACK_FROM_ISR == -2 && tmrCOMMAND_EXECUTE_CALLBACK == -1, "commands to call a function");
_Static_assert(tmrCOMMAND_START == 1 && tmrCOMMAND_RESET == 2 && tmrCOMMAND_STOP == 3 && tmrCOMMAND_CHANGE_PERIOD == 4 && tmrCOMMAND_DELETE == 5, "commands");
_Static_assert(tmrFIRST_FROM_ISR_COMMAND == 6 && tmrCOMMAND_START_FROM_ISR == 6 && tmrCOMMAND_RESET_FROM_ISR == 7, "commands from an interrupt");
_Static_assert(tmrCOMMAND_STOP_FROM_ISR == 8 && tmrCOMMAND_CHANGE_PERIOD_FROM_ISR == 9, "commands from an interrupt");
_Static_assert(taskSCHEDULER_RUNNING == 2 && tskNO_AFFINITY == 0x7FFFFFFF && queueSEND_TO_BACK == 0 && queueQUEUE_TYPE_BASE == 0, "FreeRTOS constants");
_Static_assert(configTIMER_TASK_PRIORITY == CONFIG_FREERTOS_TIMER_TASK_PRIORITY && portPRIVILEGE_BIT == 0, "the task's priority");
_Static_assert(configTIMER_QUEUE_LENGTH == CONFIG_FREERTOS_TIMER_QUEUE_LENGTH && configTIMER_SERVICE_TASK_CORE_AFFINITY == CONFIG_FREERTOS_TIMER_SERVICE_TASK_CORE_AFFINITY, "the queue's length, the task's core");
