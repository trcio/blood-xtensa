/* The registers and constants int_wdt.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "freertos/FreeRTOS.h"
#include "hal/mwdt_ll.h"
#include "hal/wdt_hal.h"
#include "soc/dport_reg.h"
#include "soc/interrupts.h"
#include "soc/periph_defs.h"
#include "soc/soc.h"
#include "soc/soc_caps.h"
#include "soc/timer_group_reg.h"

#if CONFIG_ESP_SYSTEM_CHECK_INT_LEVEL_5
#define NUMBER 26
#else
#define NUMBER 24
#endif

_Static_assert(SOC_TIMER_GROUPS == 2 && MWDT_LL_DEFAULT_CLK_PRESCALER == 40000, "timer groups");
_Static_assert(WDT_MWDT1 == 2 && WDT_STAGE0 == 0 && WDT_STAGE1 == 1 && WDT_STAGE_ACTION_INT == 1 && WDT_STAGE_ACTION_RESET_SYSTEM == 3, "the watchdog");
_Static_assert(sizeof(wdt_hal_context_t) == 8 && PERIPH_TIMG1_MODULE == 9, "its context and module");
_Static_assert(DPORT_PERIP_CLK_EN_REG == 0x3FF000C0 && DPORT_PERIP_RST_EN_REG == 0x3FF000C4, "clocks and resets");
_Static_assert(DPORT_TIMERGROUP1_CLK_EN == 1 << 15 && DPORT_TIMERGROUP1_RST == 1 << 15, "timer group 1");
_Static_assert(TIMG_WDTCONFIG0_REG(1) == 0x3FF60048 && TIMG_WDT_FLASHBOOT_MOD_EN == 1 << 14, "wdtconfig0");
_Static_assert(ETS_TG1_WDT_LEVEL_INTR_SOURCE == 20 && ETS_INT_WDT_INUM == NUMBER, "interrupts");
_Static_assert(portTICK_PERIOD_MS == 1000 / CONFIG_FREERTOS_HZ, "the tick");
#if defined(SOC_CPU_HAS_FLEXIBLE_INTC) || defined(SOC_TIMER_SUPPORT_SLEEP_RETENTION)
#error "int_wdt.blood leaves out what the ESP32 lacks"
#endif
