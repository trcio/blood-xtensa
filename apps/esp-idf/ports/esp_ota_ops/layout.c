/* The C types and constants esp_ota_ops.blood spells out, checked by the compiler that builds IDF. `ota_ops_entry_t` is a type of
 * esp_ota_ops.c's own, so nothing else reads one. */
#include <stddef.h>
#include "esp_app_desc.h"
#include "esp_bootloader_desc.h"
#include "esp_flash_partitions.h"
#include "esp_image_format.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_partition.h"
#include "soc/soc_caps.h"
#include "spi_flash_mmap.h"

#define AT(type, field, offset) _Static_assert(offsetof(type, field) == (offset), #type " " #field)
AT(esp_partition_t, flash_chip, 0); AT(esp_partition_t, type, 4); AT(esp_partition_t, subtype, 8); AT(esp_partition_t, address, 12); AT(esp_partition_t, size, 16);
AT(esp_partition_t, erase_size, 20); AT(esp_partition_t, label, 24); AT(esp_partition_t, encrypted, 41);
_Static_assert(sizeof(esp_partition_t) == 44, "esp_partition_t");
AT(esp_ota_select_entry_t, ota_seq, 0); AT(esp_ota_select_entry_t, seq_label, 4); AT(esp_ota_select_entry_t, ota_state, 24); AT(esp_ota_select_entry_t, crc, 28);
_Static_assert(sizeof(esp_ota_select_entry_t) == 32, "esp_ota_select_entry_t");
AT(esp_partition_pos_t, offset, 0); AT(esp_partition_pos_t, size, 4);
_Static_assert(sizeof(esp_partition_pos_t) == 8 && sizeof(esp_image_metadata_t) == 4 * 66, "images");
_Static_assert(sizeof(esp_image_header_t) + sizeof(esp_image_segment_header_t) == 32 && ESP_IMAGE_HEADER_MAGIC == 0xE9, "images");
_Static_assert(ESP_IMAGE_VERIFY == 0 && ESP_IMAGE_VERIFY_SILENT == 1, "esp_image_load_mode_t");
AT(esp_app_desc_t, magic_word, 0); AT(esp_app_desc_t, secure_version, 4); AT(esp_bootloader_desc_t, magic_byte, 0);
_Static_assert(sizeof(esp_app_desc_t) == 256 && ESP_APP_DESC_MAGIC_WORD == 0xABCD5432, "esp_app_desc_t");
_Static_assert(sizeof(esp_bootloader_desc_t) == 80 && ESP_BOOTLOADER_DESC_MAGIC_BYTE == 80, "esp_bootloader_desc_t");
_Static_assert(ESP_PARTITION_TYPE_APP == 0 && ESP_PARTITION_TYPE_DATA == 1 && ESP_PARTITION_SUBTYPE_ANY == 0xff && ESP_PARTITION_SUBTYPE_DATA_OTA == 0, "partitions");
_Static_assert(ESP_PARTITION_SUBTYPE_APP_FACTORY == 0 && ESP_PARTITION_SUBTYPE_APP_OTA_MIN == 0x10 && ESP_PARTITION_SUBTYPE_APP_OTA_0 == 0x10, "partitions");
_Static_assert(ESP_PARTITION_SUBTYPE_APP_OTA_MAX == 0x20 && ESP_PARTITION_SUBTYPE_APP_TEST == 0x20 && ESP_PARTITION_MMAP_DATA == 0, "partitions");
_Static_assert(ESP_OTA_IMG_NEW == 0 && ESP_OTA_IMG_PENDING_VERIFY == 1 && ESP_OTA_IMG_VALID == 2 && ESP_OTA_IMG_INVALID == 3 && ESP_OTA_IMG_ABORTED == 4, "states");
_Static_assert(ESP_OTA_IMG_UNDEFINED == 0xFFFFFFFF && OTA_SIZE_UNKNOWN == 0xffffffff && OTA_WITH_SEQUENTIAL_WRITES == 0xfffffffe, "states and sizes");
_Static_assert(ESP_ERR_OTA_PARTITION_CONFLICT == 0x1501 && ESP_ERR_OTA_VALIDATE_FAILED == 0x1503 && ESP_ERR_OTA_SMALL_SEC_VER == 0x1504, "esp_err_t");
_Static_assert(ESP_ERR_OTA_ROLLBACK_FAILED == 0x1505 && ESP_ERR_OTA_ROLLBACK_INVALID_STATE == 0x1506 && ESP_FAIL == -1, "esp_err_t");
_Static_assert(ESP_ERR_INVALID_STATE == 0x103 && ESP_ERR_NOT_FOUND == 0x105 && ESP_ERR_NOT_SUPPORTED == 0x106 && SPI_FLASH_CACHE2PHYS_FAIL == 0xffffffff, "esp_err_t");
_Static_assert(sizeof(esp_ota_handle_t) == 4 && sizeof(bool) == 1 && ESP_LOG_DEBUG == 4, "sizes");
#if SOC_SUPPORT_SECURE_BOOT_REVOKE_KEY && CONFIG_SECURE_BOOT_V2_ENABLED
#error "this chip can revoke a secure boot key, and the port has no esp_ota_revoke_secure_boot_public_key"
#endif
