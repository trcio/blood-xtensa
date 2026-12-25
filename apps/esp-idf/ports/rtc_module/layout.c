/* What rtc_module.blood spells out, checked by the compiler that builds IDF. */
#include "esp_heap_caps.h"
#include "esp_intr_alloc.h"
#include "esp_private/rtc_ctrl.h"
#include "soc/interrupts.h"
#include "soc/rtc_cntl_reg.h"
#include "soc/soc_caps.h"

_Static_assert(RTC_CNTL_INT_ENA_REG == 0x3ff4803c && RTC_CNTL_INT_ST_REG == 0x3ff48044 && RTC_CNTL_INT_CLR_REG == 0x3ff48048, "registers");
_Static_assert(ETS_RTC_CORE_INTR_SOURCE == 46 && ESP_INTR_FLAG_IRAM == 1 << 10 && MALLOC_CAP_INTERNAL == 1 << 11 && RTC_INTR_FLAG_IRAM == 1, "flags");
#if !SOC_LP_PERIPH_SHARE_INTERRUPT
#error "rtc_module.blood has the ESP32's way only"
#endif
