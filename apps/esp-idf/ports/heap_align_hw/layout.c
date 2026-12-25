/* The capabilities heap_align_hw.blood spells out, checked by the compiler that builds IDF. */
#include "esp_heap_caps.h"
#include "soc/soc_caps.h"

_Static_assert(MALLOC_CAP_DMA == 1 << 3 && MALLOC_CAP_SPIRAM == 1 << 10 && MALLOC_CAP_DMA_DESC_AHB == 1 << 17 && MALLOC_CAP_DMA_DESC_AXI == 1 << 18, "capabilities");
_Static_assert(MALLOC_CAP_CACHE_ALIGNED == 1 << 19 && MALLOC_CAP_SIMD == 1 << 20 && (unsigned)MALLOC_CAP_INVALID == 1u << 31, "capabilities");
#if SOC_SIMD_INSTRUCTION_SUPPORTED || SOC_CACHE_INTERNAL_MEM_VIA_L1CACHE || SOC_AXI_GDMA_SUPPORTED
#error "heap_align_hw.blood leaves out what the ESP32 lacks"
#endif
