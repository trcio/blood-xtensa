/* The interrupt stacks and the offsets into a task's control block, which portasm.S and xtensa_context.S read, as port.c
 * defines them; and the C types and constants port.blood spells out, checked by the compiler that builds IDF. */
#include <xtensa/config/core.h>
#include <xtensa_context.h>
#include "kernel_layout.h"
#include "esp_attr.h"
#include "esp_cpu.h"
#include "soc/soc_caps.h"
#include "spinlock.h"

const DRAM_ATTR uint32_t offset_pxEndOfStack = offsetof(StaticTask_t, pxDummy8);
const DRAM_ATTR uint32_t offset_cpsa = XT_CP_SIZE;
#if configNUM_CORES > 1
const DRAM_ATTR uint32_t offset_xCoreID = offsetof(StaticTask_t, xDummyCoreID);
#endif
volatile StackType_t DRAM_ATTR __attribute__((aligned(16))) port_IntStack[portNUM_PROCESSORS][configISR_STACK_SIZE];
#if CONFIG_FREERTOS_TLSP_DELETION_CALLBACKS
/* Where the pointers begin, whose callbacks follow them. */
const uint32_t blood_port_pointers = offsetof(StaticTask_t, pvDummy15);
_Static_assert(configNUM_THREAD_LOCAL_STORAGE_POINTERS == 2 * CONFIG_FREERTOS_THREAD_LOCAL_STORAGE_POINTERS, "a callback for each");
#endif

#define IS(name, value) _Static_assert((name) == (value), #name)
IS(XCHAL_CP_NUM > 0, 1); IS(XT_CP_SIZE, 96); IS(XCHAL_TOTAL_SA_ALIGN, 4); IS(XT_STK_FRMSZ, 192); IS(XT_STK_EXTRA, 112); IS(portBYTE_ALIGNMENT, 16);
IS(offsetof(XtExcFrame, exit), 0); IS(offsetof(XtExcFrame, pc), 4); IS(offsetof(XtExcFrame, ps), 8); IS(offsetof(XtExcFrame, a0), 12);
IS(offsetof(XtExcFrame, a1), 16); IS(offsetof(XtExcFrame, a6), 36); IS(offsetof(XtExcFrame, a7), 40);
IS(PS_UM | PS_EXCM | PS_WOE | PS_CALLINC(1), 0x50030);
#ifdef XT_USE_SWPRI
#error "port.blood sets no virtual priority"
#endif
IS(SOC_CPU_WATCHPOINTS_NUM, 2); IS(ESP_CPU_WATCHPOINT_STORE, 1); IS(configTICK_RATE_HZ, CONFIG_FREERTOS_HZ);
IS(SPINLOCK_FREE, 0xB33FFFFF); IS(SPINLOCK_WAIT_FOREVER, -1); IS(SPINLOCK_NO_WAIT, 0);
