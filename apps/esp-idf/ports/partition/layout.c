/* The C types and constants partition.blood spells out, checked by the compiler that builds IDF. The list's items and the iterator are
 * types of partition.c's own, so nothing else reads them. */
#include <inttypes.h>
#include <stddef.h>
#include <sys/lock.h>
#include "esp_flash.h"
#include "esp_flash_partitions.h"
#include "esp_log.h"
#include "esp_partition.h"
#include "esp_rom_md5.h"
#include "spi_flash_mmap.h"

#define AT(type, field, offset) _Static_assert(offsetof(type, field) == (offset), #type " " #field)
AT(esp_partition_t, flash_chip, 0); AT(esp_partition_t, type, 4); AT(esp_partition_t, subtype, 8); AT(esp_partition_t, address, 12);
AT(esp_partition_t, size, 16); AT(esp_partition_t, erase_size, 20); AT(esp_partition_t, label, 24); AT(esp_partition_t, encrypted, 41); AT(esp_partition_t, readonly, 42);
_Static_assert(sizeof(esp_partition_t) == 44 && sizeof(((esp_partition_t *)0)->label) == 17 && sizeof(esp_partition_type_t) == 4 && sizeof(esp_partition_subtype_t) == 4, "esp_partition_t");
AT(esp_partition_info_t, magic, 0); AT(esp_partition_info_t, type, 2); AT(esp_partition_info_t, subtype, 3); AT(esp_partition_info_t, pos.offset, 4);
AT(esp_partition_info_t, pos.size, 8); AT(esp_partition_info_t, label, 12); AT(esp_partition_info_t, flags, 28);
_Static_assert(sizeof(esp_partition_info_t) == 32 && sizeof(((esp_partition_info_t *)0)->label) == 16, "esp_partition_info_t");
_Static_assert(sizeof(md5_context_t) == 88 && ESP_ROM_MD5_DIGEST_LEN == 16 && ESP_PARTITION_MD5_OFFSET == 16, "md5");
_Static_assert(ESP_PARTITION_MAGIC == 0x50AA && ESP_PARTITION_MAGIC_MD5 == 0xEBEB && PART_FLAG_ENCRYPTED == 1 && PART_FLAG_READONLY == 2, "the table");
_Static_assert(ESP_PARTITION_TYPE_APP == 0 && ESP_PARTITION_TYPE_DATA == 1 && ESP_PARTITION_TYPE_BOOTLOADER == 2 && ESP_PARTITION_TYPE_PARTITION_TABLE == 3, "types");
_Static_assert(ESP_PARTITION_TYPE_ANY == 0xff && ESP_PARTITION_SUBTYPE_ANY == 0xff, "wildcards");
_Static_assert(ESP_PARTITION_SUBTYPE_DATA_OTA == 0 && ESP_PARTITION_SUBTYPE_DATA_NVS == 2 && ESP_PARTITION_SUBTYPE_DATA_NVS_KEYS == 4, "subtypes");
AT(esp_flash_t, size, 20);
_Static_assert(SPI_FLASH_SEC_SIZE == 4096 && SPI_FLASH_MMAP_DATA == 0 && ESP_PARTITION_MMAP_DATA == 0 && SPI_FLASH_MMU_PAGE_SIZE == CONFIG_MMU_PAGE_SIZE, "flash");
_Static_assert(sizeof(_lock_t) == 4 && sizeof(spi_flash_mmap_handle_t) == 4 && ESP_PARTITION_TABLE_OFFSET == CONFIG_PARTITION_TABLE_OFFSET, "sizes");
_Static_assert(ESP_ERR_NO_MEM == 0x101 && ESP_ERR_INVALID_ARG == 0x102 && ESP_ERR_INVALID_STATE == 0x103 && ESP_ERR_INVALID_SIZE == 0x104, "esp_err_t");
_Static_assert(ESP_ERR_NOT_FOUND == 0x105 && ESP_ERR_NOT_SUPPORTED == 0x106 && ESP_LOG_VERBOSE == 5, "esp_err_t and levels");
