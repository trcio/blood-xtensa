/* What task_wdt_impl_timergroup.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "esp_task_wdt.h"
#include "hal/mwdt_ll.h"
#include "hal/wdt_hal.h"
#include "soc/dport_reg.h"
#include "soc/interrupts.h"
#include "soc/periph_defs.h"
#include "soc/soc_caps.h"
#include "soc/timer_group_reg.h"

_Static_assert(sizeof(wdt_hal_context_t) == 8 && offsetof(esp_task_wdt_config_t, timeout_ms) == 0, "structs");
_Static_assert(WDT_MWDT0 == 1 && WDT_STAGE0 == 0 && WDT_STAGE1 == 1 && WDT_STAGE_ACTION_INT == 1 && WDT_STAGE_ACTION_RESET_SYSTEM == 3, "the watchdog");
_Static_assert(MWDT_LL_DEFAULT_CLK_PRESCALER == 40000 && ETS_TG0_WDT_LEVEL_INTR_SOURCE == 16 && PERIPH_TIMG0_MODULE == 8, "its clock and interrupt");
_Static_assert(DPORT_PERIP_CLK_EN_REG == 0x3ff000c0 && DPORT_PERIP_RST_EN_REG == 0x3ff000c4, "clocks and resets");
_Static_assert(DPORT_TIMERGROUP_CLK_EN == 1 << 13 && DPORT_TIMERGROUP_RST == 1 << 13, "timer group 0");
_Static_assert(TIMG_WDTCONFIG0_REG(0) == 0x3ff5f048 && TIMG_WDT_FLASHBOOT_MOD_EN == 1 << 14, "wdtconfig0");
#if SOC_TIMER_SUPPORT_SLEEP_RETENTION
#error "task_wdt_impl_timergroup.blood leaves out what the ESP32 lacks"
#endif
