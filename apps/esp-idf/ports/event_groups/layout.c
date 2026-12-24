/* The C types and constants event_groups.blood spells out, checked by the compiler that builds IDF. The
 * structure itself is private to event_groups.c, which holds StaticEventGroup_t to its size. */
#include "kernel_layout.h"
#include "freertos/event_groups.h"
#include "freertos/timers.h"

#if TRACE
_Static_assert(offsetof(StaticEventGroup_t, uxDummy3) == 4 + LIST_BYTES, "uxEventGroupNumber");
#endif

_Static_assert(offsetof(StaticEventGroup_t, xDummy1) == 0 && offsetof(StaticEventGroup_t, xDummy2) == 4, "uxEventBits, xTasksWaitingForBits");
_Static_assert(offsetof(StaticEventGroup_t, ucDummy4) == 4 + LIST_BYTES + 4 * TRACE, "ucStaticallyAllocated");
_Static_assert(offsetof(StaticEventGroup_t, xDummyEventGroupLock) == 8 + LIST_BYTES + 4 * TRACE, "xEventGroupLock");
_Static_assert(sizeof(StaticEventGroup_t) == 16 + LIST_BYTES + 4 * TRACE, "StaticEventGroup_t");
_Static_assert(sizeof(EventBits_t) == 4 && configUSE_16_BIT_TICKS == 0, "the control byte is the top one of 32 bits");
