/* What startup_funcs.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "esp_private/startup_internal.h"
#include "hal/wdt_hal.h"
#include "soc/rtc_cntl_reg.h"
#include "soc/soc_caps.h"

_Static_assert(sizeof(esp_system_init_fn_t) == 8 && offsetof(esp_system_init_fn_t, fn) == 0 && offsetof(esp_system_init_fn_t, cores) == 4, "a record");
_Static_assert(offsetof(esp_system_init_fn_t, stage) == 6 && ESP_SYSTEM_INIT_STAGE_CORE == 0 && ESP_SYSTEM_INIT_STAGE_SECONDARY == 1, "its stage");
_Static_assert(sizeof(wdt_hal_context_t) == 8 && offsetof(wdt_hal_context_t, inst) == 0 && WDT_RWDT == 0 && DR_REG_RTCCNTL_BASE == 0x3ff48000, "the RTC watchdog");
#if CONFIG_SPI_FLASH_ROM_IMPL || CONFIG_ESP_XT_WDT || SOC_APB_BACKUP_DMA || SOC_CAPS_NO_RESET_BY_ANA_BOD
#error "startup_funcs.blood leaves out what the ESP32 lacks"
#endif
