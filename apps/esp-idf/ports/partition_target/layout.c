/* The C types and constants partition_target.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "esp_flash_partitions.h"
#include "esp_partition.h"
#include "spi_flash_mmap.h"

#define AT(type, field, offset) _Static_assert(offsetof(type, field) == (offset), #type " " #field)
AT(esp_partition_t, flash_chip, 0); AT(esp_partition_t, type, 4); AT(esp_partition_t, address, 12); AT(esp_partition_t, size, 16);
AT(esp_partition_t, encrypted, 41); AT(esp_partition_t, readonly, 42);
_Static_assert(ESP_PARTITION_TYPE_ANY == 0xff && ESP_PARTITION_SUBTYPE_ANY == 0xff && ESP_PARTITION_TABLE_MAX_LEN == 0xC00, "partitions");
_Static_assert(SPI_FLASH_SEC_SIZE == 4096 && SPI_FLASH_MMAP_DATA == 0 && sizeof(spi_flash_mmap_memory_t) == 4 && sizeof(spi_flash_mmap_handle_t) == 4, "flash");
_Static_assert(ESP_ERR_INVALID_ARG == 0x102 && ESP_ERR_INVALID_SIZE == 0x104 && ESP_ERR_NOT_SUPPORTED == 0x106 && ESP_ERR_NOT_ALLOWED == 0x10D, "esp_err_t");
