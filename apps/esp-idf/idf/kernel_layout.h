/* What kernel.blood says of FreeRTOS's types and constants, checked by the compiler that builds IDF. Each port of a FreeRTOS file includes it from its layout.c. */
#pragma once
#include <stddef.h>
#include "freertos/FreeRTOS.h"
#include "freertos/list.h"
#include "freertos/task.h"

#ifdef CONFIG_FREERTOS_USE_LIST_DATA_INTEGRITY_CHECK_BYTES
#define GUARDS 1
#else
#define GUARDS 0
#endif
#define LIST_BYTES (20 + 12 * GUARDS)
#define ITEM_BYTES (20 + 8 * GUARDS)

_Static_assert(sizeof(List_t) == LIST_BYTES && offsetof(List_t, uxNumberOfItems) == 4 * GUARDS, "List_t");
_Static_assert(offsetof(List_t, xListEnd) == 4 * GUARDS + 8, "xListEnd");
_Static_assert(sizeof(MiniListItem_t) == 12 + 4 * GUARDS && offsetof(MiniListItem_t, xItemValue) == 4 * GUARDS, "MiniListItem_t");
_Static_assert(offsetof(MiniListItem_t, pxNext) == 4 * GUARDS + 4 && offsetof(MiniListItem_t, pxPrevious) == 4 * GUARDS + 8, "MiniListItem_t's links");
_Static_assert(sizeof(ListItem_t) == ITEM_BYTES && offsetof(ListItem_t, xItemValue) == 4 * GUARDS, "ListItem_t");
_Static_assert(offsetof(ListItem_t, pxNext) == 4 * GUARDS + 4 && offsetof(ListItem_t, pxPrevious) == 4 * GUARDS + 8, "ListItem_t's links");
_Static_assert(offsetof(ListItem_t, pxContainer) == 4 * GUARDS + 16, "pxContainer");
_Static_assert(sizeof(portMUX_TYPE) == 8 && offsetof(portMUX_TYPE, owner) == 0 && offsetof(portMUX_TYPE, count) == 4, "portMUX_TYPE");
_Static_assert(portMUX_FREE_VAL == 0xB33FFFFF && portMUX_NO_TIMEOUT == -1, "portMUX_FREE_VAL");
_Static_assert(portMAX_DELAY == 0xffffffffUL && taskSCHEDULER_SUSPENDED == 0 && XCHAL_EXCM_LEVEL == 3, "FreeRTOS constants");

#ifdef CONFIG_FREERTOS_USE_TRACE_FACILITY
#define TRACE 1
#else
#define TRACE 0
#endif
/* Amazon's SMP kernel, which only list.blood goes into, has other queues. */
#ifndef CONFIG_FREERTOS_SMP
_Static_assert(sizeof(StaticQueue_t) == 44 + 2 * LIST_BYTES + 8 * TRACE, "StaticQueue_t");
#endif
_Static_assert(sizeof(TimeOut_t) == 8, "TimeOut_t");
