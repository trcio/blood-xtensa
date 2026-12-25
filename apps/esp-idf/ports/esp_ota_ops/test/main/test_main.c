#include <string.h>
#include "esp_flash.h"
#include "esp_image_format.h"
#include "esp_partition.h"
#include "faults.h"
#include "spi_flash_mmap.h"
#include "unity.h"
#include "unity_test_runner.h"

fault_t f_erase, f_write, f_write_encrypted, f_map, f_verify;
int f_torn;
bool f_encryption, f_verify_real = true, f_restart_armed;
uint32_t f_running_at, f_secure_version;
const uint8_t *f_table;
int f_burnt;
jmp_buf f_restart;

void faults_clear(void)
{
    f_erase = f_write = f_write_encrypted = f_map = f_verify = (fault_t) { 0 };
    f_torn = 0; f_encryption = false; f_verify_real = true; f_running_at = 0; f_table = NULL; f_secure_version = 0; f_burnt = 0; f_restart_armed = false;
}

static bool fails(fault_t *f, uint32_t at, uint32_t size)
{
    if (f->count < 32) { f->calls[f->count].at = at; f->calls[f->count].size = size; }
    f->count++;
    return f->fail_at && f->count >= f->fail_at && f->count < f->fail_at + (f->fail_for ? f->fail_for : 1);
}

esp_err_t __real_esp_flash_erase_region(esp_flash_t *chip, uint32_t start, uint32_t len);
esp_err_t __wrap_esp_flash_erase_region(esp_flash_t *chip, uint32_t start, uint32_t len)
{
    return fails(&f_erase, start, len) ? f_erase.error : __real_esp_flash_erase_region(chip, start, len);
}
esp_err_t __real_esp_flash_write(esp_flash_t *chip, const void *buffer, uint32_t address, uint32_t length);
esp_err_t __wrap_esp_flash_write(esp_flash_t *chip, const void *buffer, uint32_t address, uint32_t length)
{
    if (!fails(&f_write, address, length)) return __real_esp_flash_write(chip, buffer, address, length);
    if (f_torn) __real_esp_flash_write(chip, buffer, address, f_torn);
    return f_write.error;
}
esp_err_t __wrap_esp_flash_write_encrypted(esp_flash_t *chip, uint32_t address, const void *buffer, uint32_t length)
{
    // Nothing is encrypted here: the chip's key is not set, and a key is an eFuse.
    return fails(&f_write_encrypted, address, length) ? f_write_encrypted.error : __real_esp_flash_write(chip, buffer, address, length);
}
esp_err_t __real_spi_flash_mmap(size_t src_addr, size_t size, spi_flash_mmap_memory_t memory, const void **out_ptr, spi_flash_mmap_handle_t *out_handle);
esp_err_t __wrap_spi_flash_mmap(size_t src_addr, size_t size, spi_flash_mmap_memory_t memory, const void **out_ptr, spi_flash_mmap_handle_t *out_handle)
{
    if (fails(&f_map, src_addr, size)) return f_map.error;
    esp_err_t err = __real_spi_flash_mmap(src_addr, size, memory, out_ptr, out_handle);
    if (f_table && src_addr == (CONFIG_PARTITION_TABLE_OFFSET & ~0xffff) && size == 4096) *out_ptr = f_table - (CONFIG_PARTITION_TABLE_OFFSET & 0xffff);
    return err;
}
esp_err_t __real_esp_image_verify(esp_image_load_mode_t mode, const esp_partition_pos_t *part, esp_image_metadata_t *data);
esp_err_t __wrap_esp_image_verify(esp_image_load_mode_t mode, const esp_partition_pos_t *part, esp_image_metadata_t *data)
{
    if (fails(&f_verify, part->offset, mode)) return f_verify.error;
    return f_verify_real ? __real_esp_image_verify(mode, part, data) : ESP_OK;
}
bool __wrap_esp_flash_encryption_enabled(void) { return f_encryption; }
size_t __real_spi_flash_cache2phys(const void *cached);
size_t __wrap_spi_flash_cache2phys(const void *cached) { return f_running_at ? f_running_at : __real_spi_flash_cache2phys(cached); }
bool __wrap_esp_efuse_check_secure_version(uint32_t version) { return version >= f_secure_version; }
esp_err_t __wrap_esp_efuse_update_secure_version(uint32_t version) { f_burnt++; f_secure_version = version; return ESP_OK; }
void __real_esp_restart(void);
void __wrap_esp_restart(void)
{
    if (f_restart_armed) longjmp(f_restart, 1);
    __real_esp_restart();
}

void setUp(void) { faults_clear(); }
void tearDown(void) { faults_clear(); }
void app_main(void) { unity_run_menu(); }
