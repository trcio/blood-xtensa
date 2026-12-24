/* The C types and constants heap_caps_base.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "esp_heap_caps.h"
#include "heap_private.h"
#include "soc/soc.h"

_Static_assert(sizeof(((heap_t *)0)->caps) == 12 && offsetof(heap_t, start) == 12 && offsetof(heap_t, end) == 16, "heap_t");
_Static_assert(offsetof(heap_t, heap) == 28 && offsetof(heap_t, next) == 32 && sizeof(registered_heaps) == 4, "its list");
_Static_assert(HEAP_SIZE_MAX == 0x400000, "the largest allocation");
_Static_assert(MALLOC_CAP_EXEC == 1 && MALLOC_CAP_32BIT == 2 && MALLOC_CAP_8BIT == 4 && MALLOC_CAP_DMA == 8, "capabilities");
_Static_assert(SOC_DIRAM_INVERTED == 1 && SOC_DRAM_LOW != SOC_IRAM_LOW && SOC_RTC_IRAM_LOW != SOC_RTC_DRAM_LOW, "two addresses for one memory");
_Static_assert(SOC_DIRAM_DRAM_LOW == 0x3FFE0000 && SOC_DIRAM_DRAM_HIGH == 0x40000000, "D/IRAM as data");
_Static_assert(SOC_DIRAM_IRAM_LOW == 0x400A0000 && SOC_DIRAM_IRAM_HIGH == 0x400C0000, "D/IRAM as instructions");
_Static_assert(SOC_RTC_DRAM_LOW == 0x3FF80000 && SOC_RTC_DRAM_HIGH == 0x3FF82000, "RTC fast memory as data");
_Static_assert(SOC_RTC_IRAM_LOW == 0x400C0000 && SOC_RTC_IRAM_HIGH == 0x400C2000, "RTC fast memory as instructions");
_Static_assert(MULTI_HEAP_BLOCK_OWNER_SIZE() == 4 * (0
#ifdef CONFIG_HEAP_TASK_TRACKING
    + 1
#endif
), "the owner's word");
