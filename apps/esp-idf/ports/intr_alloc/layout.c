/* The C types and constants intr_alloc.blood spells out, checked by the compiler that builds IDF. The records of interrupts
   and handles are the C file's own structs, so nothing else reads them. */
#include <stddef.h>
#include <stdio.h>
#include <sys/reent.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_cpu.h"
#include "esp_err.h"
#include "esp_heap_caps.h"
#include "esp_intr_alloc.h"
#include "soc/interrupts.h"
#include "soc/soc.h"
#include "soc/soc_caps.h"
#include "xtensa/config/core-isa.h"

_Static_assert(ESP_INTR_FLAG_LEVEL1 == 2 && ESP_INTR_FLAG_LOWMED == 0x0E && ESP_INTR_FLAG_HIGH == 0xF0 && ESP_INTR_FLAG_LEVELMASK == 0xFE, "levels");
_Static_assert(ESP_INTR_FLAG_SHARED == 1 << 8 && ESP_INTR_FLAG_EDGE == 1 << 9 && ESP_INTR_FLAG_IRAM == 1 << 10 && ESP_INTR_FLAG_INTRDISABLED == 1 << 11, "flags");
_Static_assert(sizeof(esp_cpu_intr_desc_t) == 12 && offsetof(esp_cpu_intr_desc_t, priority) == 0 && offsetof(esp_cpu_intr_desc_t, type) == 4 && offsetof(esp_cpu_intr_desc_t, flags) == 8, "esp_cpu_intr_desc_t");
_Static_assert(ESP_CPU_INTR_DESC_FLAG_SPECIAL == 1 && ESP_CPU_INTR_DESC_FLAG_RESVD == 2 && ESP_CPU_INTR_TYPE_LEVEL == 0 && ESP_CPU_INTR_TYPE_EDGE == 1, "its flags and types");
_Static_assert(ETS_INTERNAL_TIMER0_INTR_SOURCE == -1 && ETS_INTERNAL_TIMER1_INTR_SOURCE == -2 && ETS_INTERNAL_TIMER2_INTR_SOURCE == -3, "the CPU's timers");
_Static_assert(ETS_INTERNAL_SW0_INTR_SOURCE == -4 && ETS_INTERNAL_SW1_INTR_SOURCE == -5 && ETS_INTERNAL_PROFILING_INTR_SOURCE == -6, "the CPU's other sources");
_Static_assert(ETS_INTERNAL_UNUSED_INTR_SOURCE == -99 && ETS_MAX_INTR_SOURCE <= 128, "sources fit 8 signed bits");
_Static_assert(SOC_IRAM_LOW == 0x40080000 && SOC_IRAM_HIGH == 0x400AA000 && SOC_CACHE_APP_LOW == 0x40078000, "IRAM");
_Static_assert(SOC_RTC_IRAM_LOW == 0x400C0000 && SOC_RTC_IRAM_HIGH == 0x400C2000 && SOC_IROM_MASK_LOW == 0x40000000 && SOC_IROM_MASK_HIGH == 0x40070000, "RTC memory and ROM");
_Static_assert(SOC_CPU_CORES_NUM == 2 && XCHAL_EXCM_LEVEL == 3, "cores and levels");
#if !CONFIG_FREERTOS_SMP
_Static_assert(tskNO_AFFINITY == 0x7FFFFFFF, "a task on either core");
#endif
_Static_assert(MALLOC_CAP_INTERNAL == 1 << 11 && MALLOC_CAP_8BIT == 1 << 2 && offsetof(struct _reent, _stdout) == 8, "heap and stdout");
_Static_assert(sizeof(portMUX_TYPE) == 8 && portMUX_FREE_VAL == 0xB33FFFFF && ESP_FAIL == -1 && ESP_ERR_NOT_FOUND == 0x105, "FreeRTOS and errors");
#if defined(SOC_CPU_HAS_FLEXIBLE_INTC) || defined(SOC_INT_PLIC_SUPPORTED)
#error "intr_alloc.blood knows interrupts of fixed level and type only"
#endif
