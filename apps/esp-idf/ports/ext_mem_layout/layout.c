/* The table of ext_mem_layout.blood, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "ext_mem_layout.h"
#include "soc/ext_mem_defs.h"

_Static_assert(sizeof(mmu_mem_region_t) == 24 && SOC_MMU_LINEAR_ADDRESS_REGION_NUM == 3, "a region");
_Static_assert(offsetof(mmu_mem_region_t, start) == 0 && offsetof(mmu_mem_region_t, end) == 4 && offsetof(mmu_mem_region_t, size) == 8, "a region");
_Static_assert(offsetof(mmu_mem_region_t, bus_id) == 12 && offsetof(mmu_mem_region_t, targets) == 16 && offsetof(mmu_mem_region_t, caps) == 20, "a region");
#define REGION(name, start, end, size) \
    _Static_assert(name##_ADDRESS_LOW == (start) && name##_ADDRESS_HIGH == (end) && SOC_BUS_SIZE(name) == (size), #name)
REGION(SOC_MMU_IRAM0_LINEAR, 0xd0000, 0x400000, 0x330000);
REGION(SOC_MMU_DROM0_LINEAR, 0x1400000, 0x1800000, 0x400000);
REGION(SOC_MMU_DRAM1_LINEAR, 0x1800000, 0x1c00000, 0x400000);
_Static_assert(CACHE_BUS_IBUS0 == 1 && CACHE_BUS_DBUS0 == 8 && CACHE_BUS_DBUS1 == 16 && MMU_TARGET_FLASH0 == 1 && MMU_TARGET_PSRAM0 == 2, "buses and memories");
_Static_assert((MMU_MEM_CAP_EXEC | MMU_MEM_CAP_32BIT) == 0x09 && (MMU_MEM_CAP_READ | MMU_MEM_CAP_32BIT | MMU_MEM_CAP_8BIT) == 0x1a, "uses");
_Static_assert((MMU_MEM_CAP_READ | MMU_MEM_CAP_WRITE | MMU_MEM_CAP_32BIT | MMU_MEM_CAP_8BIT) == 0x1e, "uses");
