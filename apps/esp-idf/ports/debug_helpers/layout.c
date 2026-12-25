/* What debug_helpers.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "esp_debug_helpers.h"
#include "esp_private/freertos_debug.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "soc/soc.h"
#include "xtensa_context.h"

_Static_assert(sizeof(esp_backtrace_frame_t) == 16 && offsetof(esp_backtrace_frame_t, pc) == 0 && offsetof(esp_backtrace_frame_t, sp) == 4, "a frame");
_Static_assert(offsetof(esp_backtrace_frame_t, next_pc) == 8 && offsetof(esp_backtrace_frame_t, exc_frame) == 12, "a frame");
_Static_assert(offsetof(XtExcFrame, pc) == 4 && offsetof(XtExcFrame, a0) == 12 && offsetof(XtExcFrame, a1) == 16 && offsetof(XtExcFrame, exccause) == 80, "XtExcFrame");
_Static_assert(EXCCAUSE_INSTR_PROHIBITED == 20 && sizeof(TaskSnapshot_t) == 12 && offsetof(TaskSnapshot_t, pxTCB) == 0 && offsetof(TaskSnapshot_t, pxTopOfStack) == 4, "TaskSnapshot_t");
_Static_assert(SOC_DRAM_LOW + 0x10 == 0x3ffae010 && SOC_DRAM_HIGH - 0x10 == 0x3ffffff0 && SOC_RTC_DRAM_LOW == 0x3ff80000 && SOC_RTC_DRAM_HIGH == 0x3ff82000, "stacks");
