/* What esp_mmu_map.blood spells out, checked by the compiler that builds IDF. mem_region_t and mem_block_t are the C file's own,
 * and nothing else reads them. */
#include <stddef.h>
#include "esp_heap_caps.h"
#include "esp_mmu_map.h"
#include "ext_mem_layout.h"
#include "hal/cache_types.h"
#include "hal/mmu_ll.h"
#include "hal/mmu_types.h"
#include "sdkconfig.h"
#include "soc/dport_reg.h"
#include "soc/ext_mem_defs.h"
#include "soc/soc_caps.h"

_Static_assert(SOC_MMU_LINEAR_ADDRESS_REGION_NUM == 3 && sizeof(mmu_mem_region_t) == 24, "g_mmu_mem_regions");
_Static_assert(offsetof(mmu_mem_region_t, start) == 0 && offsetof(mmu_mem_region_t, end) == 4 && offsetof(mmu_mem_region_t, size) == 8, "its fields");
_Static_assert(offsetof(mmu_mem_region_t, bus_id) == 12 && offsetof(mmu_mem_region_t, targets) == 16 && offsetof(mmu_mem_region_t, caps) == 20, "its fields");
_Static_assert(MMU_MEM_CAP_EXEC == 1 && MMU_MEM_CAP_WRITE == 4 && MMU_MEM_CAP_8BIT == 16 && MMU_TARGET_PSRAM0 == 2, "capabilities");
_Static_assert(MMU_VADDR_DATA == 1 && MMU_VADDR_INSTRUCTION == 2 && ESP_MMU_MMAP_FLAG_PADDR_SHARED == 1, "flags");
_Static_assert(SOC_MMU_LINEAR_ADDR_MASK == 0x1ffffff && SOC_MMU_DBUS_VADDR_BASE == 0x3e000000 && SOC_MMU_IBUS_VADDR_BASE == 0x40000000, "addresses");
_Static_assert(CACHE_BUS_IBUS0 == 1 && CACHE_BUS_IBUS1 == 2 && CACHE_BUS_IBUS2 == 4 && CACHE_BUS_DBUS0 == 8 && CACHE_BUS_DBUS1 == 16, "buses");
_Static_assert(DPORT_PRO_CACHE_CTRL1_REG == 0x3ff00044 && DPORT_APP_CACHE_CTRL1_REG == 0x3ff0005c, "registers");
_Static_assert(DPORT_PRO_CACHE_MASK_IRAM0 == 1 && DPORT_PRO_CACHE_MASK_IRAM1 == 2 && DPORT_PRO_CACHE_MASK_IROM0 == 4, "core 0's bits");
_Static_assert(DPORT_PRO_CACHE_MASK_DROM0 == 16 && DPORT_PRO_CACHE_MASK_DRAM1 == 8, "core 0's bits");
_Static_assert(DPORT_APP_CACHE_MASK_IRAM0 == 1 && DPORT_APP_CACHE_MASK_IRAM1 == 2 && DPORT_APP_CACHE_MASK_IROM0 == 4, "core 1's bits");
_Static_assert(DPORT_APP_CACHE_MASK_DROM0 == 16 && DPORT_APP_CACHE_MASK_DRAM1 == 8, "core 1's bits");
_Static_assert(SOC_IROM0_CACHE_ADDRESS_HIGH == 0x40c00000 && SOC_IROM0_CACHE_ADDRESS_LOW == 0x40800000 && SOC_IRAM1_CACHE_ADDRESS_LOW == 0x40400000, "what each bus reaches");
_Static_assert(SOC_IRAM0_CACHE_ADDRESS_LOW == 0x400d0000 && SOC_DRAM1_CACHE_ADDRESS_LOW == 0x3f800000 && SOC_DRAM1_CACHE_ADDRESS_HIGH == 0x3fc00000, "what each bus reaches");
_Static_assert(SOC_DROM0_CACHE_ADDRESS_LOW == 0x3f400000 && SOC_DROM0_CACHE_ADDRESS_HIGH == 0x3f800000, "what each bus reaches");
_Static_assert((MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) == (1 << 11 | 1 << 2) && (CONFIG_MMU_PAGE_SIZE & (CONFIG_MMU_PAGE_SIZE - 1)) == 0, "memory");
#if ESP_MMAP_TEST_ALLOW_MAP_TO_MAPPED_PADDR || SOC_MMU_PER_EXT_MEM_TARGET || SOC_MMU_PERIPH_NUM != 2
#error "esp_mmu_map.blood has the ESP32's way only"
#endif
