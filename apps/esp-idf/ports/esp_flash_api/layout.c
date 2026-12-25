/* The C types and constants esp_flash_api.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include <sys/reent.h>
#include "esp_flash.h"
#include "esp_flash_internal.h"
#include "esp_rom_spiflash.h"
#include "esp_spi_flash_counters.h"
#include "hal/esp_flash_err.h"
#include "memspi_host_driver.h"
#include "sdkconfig.h"
#include "soc/soc.h"
#include "spi_flash_chip_driver.h"
#include "spi_flash_mmap.h"

#define AT(type, field, offset) _Static_assert(offsetof(type, field) == (offset), #type " " #field)
AT(esp_flash_t, host, 0); AT(esp_flash_t, chip_drv, 4); AT(esp_flash_t, os_func, 8); AT(esp_flash_t, os_func_data, 12); AT(esp_flash_t, read_mode, 16);
AT(esp_flash_t, size, 20); AT(esp_flash_t, chip_id, 24);
AT(spi_flash_chip_t, name, 0); AT(spi_flash_chip_t, probe, 8); AT(spi_flash_chip_t, detect_size, 16); AT(spi_flash_chip_t, erase_sector, 24); AT(spi_flash_chip_t, erase_block, 28);
AT(spi_flash_chip_t, sector_size, 32); AT(spi_flash_chip_t, block_erase_size, 36); AT(spi_flash_chip_t, get_chip_write_protect, 40); AT(spi_flash_chip_t, set_chip_write_protect, 44);
AT(spi_flash_chip_t, num_protectable_regions, 48); AT(spi_flash_chip_t, protectable_regions, 52); AT(spi_flash_chip_t, get_protected_regions, 56);
AT(spi_flash_chip_t, set_protected_regions, 60); AT(spi_flash_chip_t, read, 64); AT(spi_flash_chip_t, write, 68); AT(spi_flash_chip_t, write_encrypted, 80);
AT(spi_flash_chip_t, set_io_mode, 88); AT(spi_flash_chip_t, get_io_mode, 92); AT(spi_flash_chip_t, read_id, 96); AT(spi_flash_chip_t, yield, 104);
AT(spi_flash_chip_t, sus_setup, 108); AT(spi_flash_chip_t, read_unique_id, 112); AT(spi_flash_chip_t, get_chip_caps, 116);
_Static_assert(sizeof(((spi_flash_chip_t *)0)->num_protectable_regions) == 1 && sizeof(esp_flash_region_t) == 8 && offsetof(esp_flash_region_t, size) == 4, "protectable regions");
_Static_assert(SPI_FLASH_CHIP_CAP_SUSPEND == 1 && SPI_FLASH_CHIP_CAP_32MB_SUPPORT == 2 && SPI_FLASH_CHIP_CAP_UNIQUE_ID == 4, "spi_flash_caps_t");
AT(esp_flash_os_functions_t, start, 0); AT(esp_flash_os_functions_t, end, 4); AT(esp_flash_os_functions_t, region_protected, 8);
AT(esp_flash_os_functions_t, get_temp_buffer, 16); AT(esp_flash_os_functions_t, release_temp_buffer, 20);
AT(spi_flash_host_inst_t, driver, 0); AT(memspi_host_inst_t, spi, 4); AT(spi_flash_host_driver_t, dev_config, 0); AT(spi_flash_host_driver_t, read_id, 8);
AT(spi_flash_host_driver_t, supports_direct_write, 36); AT(spi_flash_host_driver_t, supports_direct_read, 48); AT(spi_flash_host_driver_t, flush_cache, 68);
AT(esp_rom_spiflash_chip_t, device_id, 0); AT(esp_rom_spiflash_chip_t, chip_size, 4); AT(struct _reent, _stdout, 8);
#if CONFIG_SPI_FLASH_ENABLE_COUNTERS
AT(esp_flash_counters_t, read, 0); AT(esp_flash_counters_t, write, 12); AT(esp_flash_counters_t, erase, 24); AT(esp_flash_counter_t, count, 0); AT(esp_flash_counter_t, time, 4);
AT(esp_flash_counter_t, bytes, 8);
_Static_assert(sizeof(esp_flash_counters_t) == 36, "esp_flash_counters_t");
#endif
_Static_assert(SPI_FLASH_SLOWRD == 0 && SPI_FLASH_FASTRD == 1 && SPI_FLASH_DOUT == 2 && SPI_FLASH_DIO == 3 && SPI_FLASH_QOUT == 4 && SPI_FLASH_QIO == 5, "esp_flash_io_mode_t");
_Static_assert(SPI_FLASH_OPI_FLAG == 16 && SPI_FLASH_OPI_STR == 16 && SPI_FLASH_OPI_DTR == 17 && SPI_FLASH_READ_MODE_MAX == 18, "esp_flash_io_mode_t");
_Static_assert(ESP_ERR_INVALID_SIZE == 0x104 && ESP_ERR_FLASH_NO_RESPONSE == 0x108 && ESP_ERR_NOT_ALLOWED == 0x10D && ESP_ERR_FLASH_NOT_INITIALISED == 0x6003, "esp_err_t");
_Static_assert(ESP_ERR_FLASH_UNSUPPORTED_CHIP == 0x6005 && ESP_ERR_FLASH_PROTECTED == 0x6006 && ESP_FAIL == -1, "esp_err_t");
_Static_assert(SOC_DRAM_LOW == 0x3FFAE000 && SOC_DRAM_HIGH == 0x40000000 && SPI_FLASH_MMU_PAGE_SIZE == CONFIG_MMU_PAGE_SIZE && SPI_FLASH_MMAP_DATA == 0, "memory");
#ifndef CONFIG_SPI_FLASH_WRITE_CHUNK_SIZE
#error "the port takes the size of a write from the configuration"
#endif
#if CONFIG_SPI_FLASH_ROM_IMPL
#error "the port has only what esp_flash_api.c does on the ESP32"
#endif
