/* The task control block as tasks.c has it, held to StaticTask_t, which everything else reads it by, and to the offsets
 * tasks.blood spells out; and the lists and variables of tasks.c that debuggers look for, under their own names. gdb gets
 * the types of both from here. */
#include <stdlib.h>
#include "kernel_layout.h"
#include "esp_attr.h"
#include "esp_private/freertos_debug.h"
#include "esp_private/freertos_idf_additions_priv.h"
#include "freertos/idf_additions.h"

typedef struct tskTaskControlBlock {
    volatile StackType_t *pxTopOfStack;
    ListItem_t xStateListItem;
    ListItem_t xEventListItem;
    UBaseType_t uxPriority;
    StackType_t *pxStack;
    char pcTaskName[configMAX_TASK_NAME_LEN];
#if configNUMBER_OF_CORES > 1
    BaseType_t xCoreID;
#endif
    StackType_t *pxEndOfStack;
#if configUSE_TRACE_FACILITY == 1
    UBaseType_t uxTCBNumber;
    UBaseType_t uxTaskNumber;
#endif
    UBaseType_t uxBasePriority;
    UBaseType_t uxMutexesHeld;
#if configUSE_APPLICATION_TASK_TAG == 1
    TaskHookFunction_t pxTaskTag;
#endif
#if configNUM_THREAD_LOCAL_STORAGE_POINTERS > 0
    void *pvThreadLocalStoragePointers[configNUM_THREAD_LOCAL_STORAGE_POINTERS];
#endif
#if configGENERATE_RUN_TIME_STATS == 1
    configRUN_TIME_COUNTER_TYPE ulRunTimeCounter;
#endif
    configTLS_BLOCK_TYPE xTLSBlock;
    volatile uint32_t ulNotifiedValue[configTASK_NOTIFICATION_ARRAY_ENTRIES];
    volatile uint8_t ucNotifyState[configTASK_NOTIFICATION_ARRAY_ENTRIES];
    uint8_t ucStaticallyAllocated;
    uint8_t ucDelayAborted;
} TCB_t;

/* What tasks.blood works out, by the same steps. */
#define UP(n, to) (((n) + (to) - 1) / (to) * (to))
#define PRIORITY (4 + 2 * ITEM_BYTES)
#define CORE UP(PRIORITY + 8 + configMAX_TASK_NAME_LEN, 4)
#define END_OF_STACK (CORE + 4 * (configNUMBER_OF_CORES > 1))
#define BASE_PRIORITY (END_OF_STACK + 4 + 8 * TRACE)
#if configUSE_APPLICATION_TASK_TAG == 1
#define TAGS 1
_Static_assert(offsetof(TCB_t, pxTaskTag) == BASE_PRIORITY + 8, "pxTaskTag");
#else
#define TAGS 0
#endif
#define POINTERS (BASE_PRIORITY + 8 + 4 * TAGS)
#define AFTER_POINTERS (POINTERS + 4 * configNUM_THREAD_LOCAL_STORAGE_POINTERS)
#if configGENERATE_RUN_TIME_STATS == 1
#define COUNTER_BYTES ((int)sizeof(configRUN_TIME_COUNTER_TYPE))
_Static_assert(offsetof(TCB_t, ulRunTimeCounter) == UP(AFTER_POINTERS, COUNTER_BYTES), "ulRunTimeCounter");
#define REENT (UP(AFTER_POINTERS, COUNTER_BYTES) + COUNTER_BYTES)
#else
#define REENT AFTER_POINTERS
#endif
#define NOTIFIED (REENT + 240)
#define STATES (NOTIFIED + 4 * configTASK_NOTIFICATION_ARRAY_ENTRIES)
#define AT(field, offset) _Static_assert(offsetof(TCB_t, field) == (offset), #field)
#define SAME(field, dummy) _Static_assert(offsetof(TCB_t, field) == offsetof(StaticTask_t, dummy), #field " and " #dummy)
AT(pxTopOfStack, 0); AT(xStateListItem, 4); AT(xEventListItem, 4 + ITEM_BYTES); AT(uxPriority, PRIORITY); AT(pxStack, PRIORITY + 4);
AT(pcTaskName, PRIORITY + 8); AT(pxEndOfStack, END_OF_STACK); AT(uxBasePriority, BASE_PRIORITY); AT(uxMutexesHeld, BASE_PRIORITY + 4);
AT(xTLSBlock, REENT); AT(ulNotifiedValue, NOTIFIED); AT(ucNotifyState, STATES);
AT(ucStaticallyAllocated, STATES + configTASK_NOTIFICATION_ARRAY_ENTRIES); AT(ucDelayAborted, STATES + configTASK_NOTIFICATION_ARRAY_ENTRIES + 1);
SAME(pxTopOfStack, pxDummy1); SAME(xStateListItem, xDummy3); SAME(uxPriority, uxDummy5); SAME(pxStack, pxDummy6); SAME(pcTaskName, ucDummy7);
SAME(pxEndOfStack, pxDummy8); SAME(uxBasePriority, uxDummy12); SAME(xTLSBlock, xDummy17); SAME(ulNotifiedValue, ulDummy18);
SAME(ucNotifyState, ucDummy19); SAME(ucStaticallyAllocated, uxDummy20); SAME(ucDelayAborted, ucDummy21);
#if configNUMBER_OF_CORES > 1
AT(xCoreID, CORE); SAME(xCoreID, xDummyCoreID);
#endif
#if TRACE
AT(uxTCBNumber, END_OF_STACK + 4); AT(uxTaskNumber, END_OF_STACK + 8);
#endif
#if configNUM_THREAD_LOCAL_STORAGE_POINTERS > 0
AT(pvThreadLocalStoragePointers, POINTERS); SAME(pvThreadLocalStoragePointers, pvDummy15);
#endif
_Static_assert(sizeof(TCB_t) == sizeof(StaticTask_t), "StaticTask_t");
_Static_assert(sizeof(TCB_t) == UP(STATES + configTASK_NOTIFICATION_ARRAY_ENTRIES + 2, _Alignof(TCB_t)), "TCB_t");
_Static_assert(_Alignof(TCB_t) == (sizeof(configRUN_TIME_COUNTER_TYPE) == 8 && configGENERATE_RUN_TIME_STATS ? 8 : 4), "TCB_t's alignment");

/* Debuggers find tasks by these. The assembly in portasm.S reads the first one. */
TCB_t *volatile pxCurrentTCBs[configNUMBER_OF_CORES];
List_t pxReadyTasksLists[configMAX_PRIORITIES];
List_t xDelayedTaskList1, xDelayedTaskList2, *volatile pxDelayedTaskList, *volatile pxOverflowDelayedTaskList;
List_t xPendingReadyList[configNUMBER_OF_CORES], xTasksWaitingTermination, xSuspendedTaskList;
volatile UBaseType_t uxCurrentNumberOfTasks;
volatile BaseType_t xSchedulerRunning;
const volatile UBaseType_t uxTopUsedPriority = configMAX_PRIORITIES - 1U;

#if CONFIG_FREERTOS_DEBUG_OCDAWARE
/* Its size, its version, the kernel's three, uxTopUsedPriority, and two offsets, of which the configuration moves one. */
const DRAM_ATTR uint8_t FreeRTOS_openocd_params[8] = {
    8, 1, tskKERNEL_VERSION_MAJOR, tskKERNEL_VERSION_MINOR, tskKERNEL_VERSION_BUILD, configMAX_PRIORITIES - 1,
    offsetof(TCB_t, pxTopOfStack), offsetof(TCB_t, pcTaskName),
};
#endif

// What a wrong notification index is refused with, as `configASSERT` spells it: with the configuration's number.
#define WORDS(x) #x
#define ASSERTED(x) WORDS(x)
const char blood_tasks_index_to_notify[] = ASSERTED(uxIndexToNotify < configTASK_NOTIFICATION_ARRAY_ENTRIES);
const char blood_tasks_index_to_wait[] = ASSERTED(uxIndexToWait < configTASK_NOTIFICATION_ARRAY_ENTRIES);
const char blood_tasks_index_to_clear[] = ASSERTED(uxIndexToClear < configTASK_NOTIFICATION_ARRAY_ENTRIES);

#define IS(name, value) _Static_assert((name) == (value), #name)
IS(configMAX_PRIORITIES, 25); IS(tskIDLE_PRIORITY, 0); IS(tskNO_AFFINITY, 0x7FFFFFFF); IS(CONFIG_FREERTOS_NO_AFFINITY, 0x7FFFFFFF);
IS(sizeof(StackType_t), 1); IS(portBYTE_ALIGNMENT, 16); IS(portSTACK_GROWTH, -1); IS(configUSE_PREEMPTION, 1); IS(configUSE_TIME_SLICING, 1);
IS(configIDLE_SHOULD_YIELD, 0); IS(configINITIAL_TICK_COUNT, 0); IS(portTICK_TYPE_IS_ATOMIC, 1); IS(configSTACK_ALLOCATION_FROM_SEPARATE_HEAP, 0);
#if CONFIG_FREERTOS_CHECK_STACKOVERFLOW_CANARY
IS(configCHECK_FOR_STACK_OVERFLOW, 2);
#elif CONFIG_FREERTOS_CHECK_STACKOVERFLOW_PTRVAL
IS(configCHECK_FOR_STACK_OVERFLOW, 1);
#else
IS(configCHECK_FOR_STACK_OVERFLOW, 0);
#endif
IS(taskSCHEDULER_NOT_STARTED, 1); IS(taskSCHEDULER_RUNNING, 2); IS(errCOULD_NOT_ALLOCATE_REQUIRED_MEMORY, -1); IS(pdPASS, 1); IS(pdFAIL, 0);
IS(eRunning, 0); IS(eReady, 1); IS(eBlocked, 2); IS(eSuspended, 3); IS(eDeleted, 4); IS(eInvalid, 5);
IS(eNoAction, 0); IS(eSetBits, 1); IS(eIncrement, 2); IS(eSetValueWithOverwrite, 3); IS(eSetValueWithoutOverwrite, 4);
#if configUSE_TICKLESS_IDLE
IS(eAbortSleep, 0); IS(eStandardSleep, 1); IS(eNoTasksWaitingTimeout, 2);
#endif
IS(offsetof(TaskStatus_t, pcTaskName), 4); IS(offsetof(TaskStatus_t, xTaskNumber), 8); IS(offsetof(TaskStatus_t, eCurrentState), 12);
IS(offsetof(TaskStatus_t, uxCurrentPriority), 16); IS(offsetof(TaskStatus_t, uxBasePriority), 20); IS(offsetof(TaskStatus_t, ulRunTimeCounter), 24);
#define COUNTED (24 + (int)sizeof(configRUN_TIME_COUNTER_TYPE))
IS(offsetof(TaskStatus_t, pxStackBase), COUNTED); IS(offsetof(TaskStatus_t, usStackHighWaterMark), COUNTED + 4);
#if configTASKLIST_INCLUDE_COREID == 1
IS(offsetof(TaskStatus_t, xCoreID), COUNTED + 8); IS(sizeof(TaskStatus_t), UP(COUNTED + 12, _Alignof(TaskStatus_t)));
#else
IS(sizeof(TaskStatus_t), UP(COUNTED + 8, _Alignof(TaskStatus_t)));
#endif
#if CONFIG_FREERTOS_GENERATE_RUN_TIME_STATS && CONFIG_FREERTOS_RUN_TIME_COUNTER_TYPE_U64
IS(sizeof(configRUN_TIME_COUNTER_TYPE), 8);
#else
IS(sizeof(configRUN_TIME_COUNTER_TYPE), 4);
#endif
IS(sizeof(TaskSnapshot_t), 12); IS(offsetof(TaskSnapshot_t, pxTopOfStack), 4); IS(offsetof(TaskSnapshot_t, pxEndOfStack), 8);
IS(offsetof(TaskIterator_t, pxNextListItem), 4); IS(offsetof(TaskIterator_t, pxTaskHandle), 8); IS(sizeof(TaskIterator_t), 12);
IS(offsetof(prvTaskSavedPriority_t, uxBasePriority), 4); IS(offsetof(TimeOut_t, xTimeOnEntering), 4);
IS(offsetof(List_t, pxIndex), LIST_BYTES - 16 - 8 * GUARDS);
