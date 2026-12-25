/* The ESP32's address ranges, as esp_memory_utils.blood spells them out, checked by the compiler that builds IDF. */
#include "soc/soc.h"
#include "soc/soc_caps.h"

_Static_assert(SOC_IROM_LOW == 0x400d0000 && SOC_IROM_HIGH == 0x40400000 && SOC_IRAM_LOW == 0x40080000 && SOC_IRAM_HIGH == 0x400aa000, "code");
_Static_assert(SOC_IROM_MASK_LOW == 0x40000000 && SOC_IROM_MASK_HIGH == 0x40070000, "the ROM");
_Static_assert(SOC_CACHE_APP_LOW == 0x40078000 && SOC_CACHE_APP_HIGH == 0x40080000, "core 1's cache");
_Static_assert(SOC_RTC_IRAM_LOW == 0x400c0000 && SOC_RTC_IRAM_HIGH == 0x400c2000 && SOC_RTC_DRAM_LOW == 0x3ff80000 && SOC_RTC_DRAM_HIGH == 0x3ff82000, "RTC fast memory");
_Static_assert(SOC_BYTE_ACCESSIBLE_LOW == 0x3ff90000 && SOC_BYTE_ACCESSIBLE_HIGH == 0x40000000, "data");
#if SOC_PSRAM_DMA_CAPABLE || !SOC_SPIRAM_SUPPORTED || !SOC_RTC_FAST_MEM_SUPPORTED
#error "esp_memory_utils.blood has the ESP32's answers only"
#endif
