/* What esp_cache.blood spells out, checked by the compiler that builds IDF. */
#include "esp_cache.h"
#include "esp_heap_caps.h"
#include "esp_private/esp_cache_private.h"
#include "hal/cache_ll.h"
#include "hal/cache_types.h"
#include "soc/soc_caps.h"

_Static_assert(ESP_CACHE_MSYNC_FLAG_UNALIGNED == 1 << 1 && ESP_CACHE_MSYNC_FLAG_DIR_C2M == 1 << 2 && ESP_CACHE_MSYNC_FLAG_DIR_M2C == 1 << 3, "flags");
_Static_assert(ESP_CACHE_MSYNC_FLAG_TYPE_DATA == 1 << 4 && ESP_CACHE_MSYNC_FLAG_TYPE_INST == 1 << 5, "flags");
_Static_assert(CACHE_LL_LEVEL_INT_MEM == 0 && CACHE_LL_LEVEL_EXT_MEM == 1 && CACHE_TYPE_DATA == 0 && CACHE_TYPE_INSTRUCTION == 1 && CACHE_TYPE_ALL == 2, "caches");
_Static_assert(MALLOC_CAP_DMA == 1 << 3 && MALLOC_CAP_SPIRAM == 1 << 10 && MALLOC_CAP_INTERNAL == 1 << 11, "capabilities");
#if SOC_CACHE_WRITEBACK_SUPPORTED || SOC_CACHE_FREEZE_SUPPORTED || SOC_CACHE_INTERNAL_MEM_VIA_L1CACHE || CONFIG_ESP_MM_CACHE_MSYNC_C2M_CHUNKED_OPS
#error "esp_cache.blood leaves out what the ESP32 lacks"
#endif
