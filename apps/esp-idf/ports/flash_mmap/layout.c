/* The C types and constants flash_mmap.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include <sys/reent.h>
#include "sdkconfig.h"
#include "esp_heap_caps.h"
#include "esp_mmu_map.h"
#include "esp_rom_spiflash.h"
#include "hal/mmu_types.h"
#include "spi_flash_mmap.h"

_Static_assert(SPI_FLASH_MMAP_DATA == 0 && SPI_FLASH_MMAP_INST == 1 && sizeof(spi_flash_mmap_memory_t) == 4 && sizeof(spi_flash_mmap_handle_t) == 4, "spi_flash_mmap.h");
_Static_assert(MMU_MEM_CAP_EXEC == 1 && MMU_MEM_CAP_READ == 2 && MMU_MEM_CAP_32BIT == 8 && MMU_MEM_CAP_8BIT == 16 && sizeof(mmu_mem_caps_t) == 4, "mmu_mem_caps_t");
_Static_assert(MMU_TARGET_FLASH0 == 1 && sizeof(mmu_target_t) == 4 && MMU_VADDR_DATA == 1 && MMU_VADDR_INSTRUCTION == 2 && sizeof(mmu_vaddr_t) == 4, "mmu_types.h");
_Static_assert(ESP_MMU_MMAP_FLAG_PADDR_SHARED == 1 && sizeof(esp_paddr_t) == 4 && MALLOC_CAP_INTERNAL == 1 << 11, "esp_mmu_map.h");
_Static_assert(offsetof(esp_rom_spiflash_chip_t, chip_size) == 4 && offsetof(struct _reent, _stdout) == 8, "structs");
_Static_assert(SPI_FLASH_MMU_PAGE_SIZE == CONFIG_MMU_PAGE_SIZE && SPI_FLASH_CACHE2PHYS_FAIL == 0xffffffff, "spi_flash_mmap.h");
_Static_assert(ESP_ERR_NO_MEM == 0x101 && ESP_ERR_INVALID_STATE == 0x103 && ESP_ERR_NOT_FOUND == 0x105, "esp_err_t");
#if CONFIG_SPIRAM_FETCH_INSTRUCTIONS || CONFIG_SPIRAM_RODATA || CONFIG_SPIRAM_FLASH_LOAD_TO_PSRAM || CONFIG_SPI_FLASH_ROM_IMPL
#error "the port has only what flash_mmap.c does on the ESP32"
#endif
