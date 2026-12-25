/* The C constants cache_utils.blood spells out, checked by the compiler that builds IDF. */
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "esp_err.h"
#include "hal/cache_ll.h"
#include "hal/cache_types.h"
#include "sdkconfig.h"
#include "soc/soc.h"
#include "soc/soc_caps.h"

_Static_assert(taskSCHEDULER_NOT_STARTED == 1 && taskSCHEDULER_RUNNING == 2 && portMAX_DELAY == 0xffffffff && queueQUEUE_TYPE_RECURSIVE_MUTEX == 4, "FreeRTOS");
_Static_assert(CACHE_LL_LEVEL_EXT_MEM == 1 && CACHE_TYPE_ALL == 2 && sizeof(cache_type_t) == 4, "cache");
_Static_assert(SOC_DRAM_LOW == 0x3FFAE000 && SOC_DRAM_HIGH == 0x40000000 && SOC_RTC_DRAM_LOW == 0x3FF80000 && SOC_RTC_DRAM_HIGH == 0x3FF82000, "memory");
#if !SOC_IDCACHE_PER_CORE || SOC_BRANCH_PREDICTOR_SUPPORTED || CONFIG_SPI_FLASH_ROM_IMPL
#error "the port has only what cache_utils.c does on the ESP32"
#endif
