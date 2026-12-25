/* What reset_reason.blood spells out, checked by the compiler that builds IDF. */
#include "esp_system.h"
#include "esp32/rom/rtc.h"
#include "soc/reset_reasons.h"
#include "soc/rtc_cntl_reg.h"

_Static_assert(RTC_RESET_CAUSE_REG == 0x3ff480b8, "the hint");
_Static_assert(RESET_REASON_CHIP_POWER_ON == 1 && RESET_REASON_CORE_SW == 3 && RESET_REASON_CPU0_SW == 12 && RESET_REASON_CORE_DEEP_SLEEP == 5, "causes");
_Static_assert(RESET_REASON_CORE_SDIO == 6 && RESET_REASON_CORE_MWDT0 == 7 && RESET_REASON_CORE_MWDT1 == 8 && RESET_REASON_CORE_RTC_WDT == 9, "causes");
_Static_assert(RESET_REASON_CPU0_MWDT0 == 11 && RESET_REASON_CPU0_RTC_WDT == 13 && RESET_REASON_SYS_RTC_WDT == 16 && RESET_REASON_SYS_BROWN_OUT == 15, "causes");
_Static_assert(ESP_RST_UNKNOWN == 0 && ESP_RST_POWERON == 1 && ESP_RST_SW == 3 && ESP_RST_PANIC == 4 && ESP_RST_INT_WDT == 5, "reasons");
_Static_assert(ESP_RST_TASK_WDT == 6 && ESP_RST_WDT == 7 && ESP_RST_DEEPSLEEP == 8 && ESP_RST_BROWNOUT == 9 && ESP_RST_SDIO == 10, "reasons");
