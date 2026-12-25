#include <stdlib.h>
#include <string.h>
#include "bootloader_common.h"
#include "esp_app_desc.h"
#include "esp_bootloader_desc.h"
#include "esp_flash.h"
#include "esp_flash_partitions.h"
#include "esp_heap_caps.h"
#include "esp_image_format.h"
#include "esp_ota_ops.h"
#include "esp_partition.h"
#include "esp_system.h"
#include "faults.h"
#include "sdkconfig.h"
#include "unity.h"

#pragma GCC diagnostic ignored "-Wdeprecated-declarations" // the old names are exports too

#ifdef CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE
#define FRESH ESP_OTA_IMG_NEW
#else
#define FRESH ESP_OTA_IMG_UNDEFINED
#endif

static const esp_partition_t *slot(int n) { const esp_partition_t *p = esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_OTA_0 + n, NULL); TEST_ASSERT_NOT_NULL(p); return p; }
static const esp_partition_t *selects(void) { const esp_partition_t *p = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_OTA, NULL); TEST_ASSERT_NOT_NULL(p); return p; }
static esp_ota_select_entry_t entry(int n) { esp_ota_select_entry_t e; TEST_ASSERT_EQUAL(ESP_OK, esp_flash_read(NULL, &e, selects()->address + 4096 * n, sizeof(e))); return e; }
static void put_entry(int n, uint32_t seq, uint32_t state)
{
    esp_ota_select_entry_t e = { .ota_seq = seq, .ota_state = state };
    memset(e.seq_label, 0xff, sizeof(e.seq_label));
    e.crc = bootloader_common_ota_select_crc(&e);
    TEST_ASSERT_EQUAL(ESP_OK, esp_partition_erase_range(selects(), 4096 * n, 4096));
    TEST_ASSERT_EQUAL(ESP_OK, esp_partition_write(selects(), 4096 * n, &e, sizeof(e)));
}
static void check_entry(int n, uint32_t seq, uint32_t state)
{
    esp_ota_select_entry_t e = entry(n);
    TEST_ASSERT_EQUAL_HEX32(seq, e.ota_seq);
    TEST_ASSERT_EQUAL_HEX32(state, e.ota_state);
    TEST_ASSERT_EQUAL_HEX32(bootloader_common_ota_select_crc(&e), e.crc);
}
/* Every case starts with nothing in otadata, and leaves it so: the next restart has to find the same app. */
static void begin_case(void) { faults_clear(); TEST_ASSERT_EQUAL(ESP_OK, esp_partition_erase_range(selects(), 0, selects()->size)); faults_clear(); }
static void end_case(void) { begin_case(); }

static uint8_t s_block[4096] __attribute__((aligned(4)));

/* Slot 1 gets a copy of the running app, which passes for a new one, by way of an update in pieces of uneven size. */
static uint32_t s_image_bytes;
static uint32_t image_bytes(void)
{
    if (!s_image_bytes) {
        const esp_partition_t *running = esp_ota_get_running_partition();
        const esp_partition_pos_t pos = { running->address, running->size };
        esp_image_metadata_t data;
        TEST_ASSERT_EQUAL(ESP_OK, esp_image_verify(ESP_IMAGE_VERIFY, &pos, &data));
        s_image_bytes = data.image_len;
    }
    return s_image_bytes;
}
static esp_err_t send(esp_ota_handle_t handle, uint32_t from, uint32_t to, uint32_t step)
{
    for (uint32_t at = from; at < to;) {
        uint32_t n = to - at < step ? to - at : step;
        TEST_ASSERT_EQUAL(ESP_OK, esp_partition_read(esp_ota_get_running_partition(), at, s_block, n));
        esp_err_t err = esp_ota_write(handle, s_block, n);
        if (err != ESP_OK) return err;
        at += n;
    }
    return ESP_OK;
}

TEST_CASE("ota: a whole update, with its size known, and booting it", "[ota][timeout=60]")
{
    begin_case();
    const esp_partition_t *p = slot(1);
    uint32_t bytes = image_bytes();
    size_t before = heap_caps_get_free_size(MALLOC_CAP_8BIT);
    esp_ota_handle_t handle = 0;
    f_erase.count = 0;
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_begin(p, bytes, &handle));
    TEST_ASSERT_NOT_EQUAL(0, handle);
    TEST_ASSERT_EQUAL(1, f_erase.count);
    TEST_ASSERT_EQUAL_HEX32(p->address, f_erase.calls[0].at);
    TEST_ASSERT_EQUAL_HEX32((bytes + 4095) & ~4095, f_erase.calls[0].size);
    TEST_ASSERT_EQUAL(ESP_OK, send(handle, 0, bytes, 3001));
    TEST_ASSERT_EQUAL(1, f_erase.count);
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_end(handle));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_NOT_FOUND, esp_ota_end(handle));
    TEST_ASSERT_EQUAL(before, heap_caps_get_free_size(MALLOC_CAP_8BIT));
    // the first entry for slot 1 is number 2, and choosing it again needs no higher one
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_set_boot_partition(p));
    check_entry(0, 2, FRESH);
    TEST_ASSERT_EQUAL_PTR(p, esp_ota_get_boot_partition());
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_set_boot_partition(p));
    check_entry(0, 2, FRESH); check_entry(1, 2, FRESH);
    esp_ota_img_states_t state = 77;
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_get_state_partition(p, &state));
    TEST_ASSERT_EQUAL_HEX32(FRESH, state);
    esp_app_desc_t desc;
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_get_partition_description(p, &desc));
    TEST_ASSERT_EQUAL_STRING("blood_ota", desc.project_name);
    TEST_ASSERT_EQUAL_PTR(esp_app_get_description(), esp_ota_get_app_description());
    char sha[65], same[65];
    TEST_ASSERT_EQUAL(esp_app_get_elf_sha256(sha, sizeof(sha)), esp_ota_get_app_elf_sha256(same, sizeof(same)));
    TEST_ASSERT_EQUAL_STRING(sha, same);
    TEST_ASSERT_EQUAL(2, esp_ota_get_app_partition_count());
    end_case();
}

TEST_CASE("ota: erasing on the way, one sector ahead", "[ota]")
{
    begin_case();
    const esp_partition_t *p = slot(1);
    esp_ota_handle_t handle;
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_begin(p, OTA_WITH_SEQUENTIAL_WRITES, &handle));
    TEST_ASSERT_EQUAL(0, f_erase.count);
    memset(s_block, 0xe9, sizeof(s_block));
    const uint16_t sizes[] = { 100, 3995, 1, 4096, 1, 4095, 4000, 200, 1 };
    const struct { uint32_t at, size; } erased[] = { {0, 0x1000}, {0x1000, 0x1000}, {0x2000, 0x1000}, {0x3000, 0x1000}, {0x4000, 0x1000} };
    for (int i = 0; i < 9; i++) TEST_ASSERT_EQUAL(ESP_OK, esp_ota_write(handle, s_block, sizes[i]));
    TEST_ASSERT_EQUAL(5, f_erase.count);
    for (int i = 0; i < 5; i++) { TEST_ASSERT_EQUAL_HEX32(p->address + erased[i].at, f_erase.calls[i].at); TEST_ASSERT_EQUAL_HEX32(erased[i].size, f_erase.calls[i].size); }
    TEST_ASSERT_EQUAL(9, f_write.count);
    TEST_ASSERT_EQUAL_HEX32(p->address + 100 + 3995 + 1 + 4096 + 1 + 4095 + 4000 + 200, f_write.calls[8].at);
    // two sectors in one write, starting inside one
    uint8_t *big = calloc(1, 9000);
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_write(handle, big, 9000));
    TEST_ASSERT_EQUAL_HEX32(p->address + 0x5000, f_erase.calls[5].at);
    TEST_ASSERT_EQUAL_HEX32(0x2000, f_erase.calls[5].size);
    free(big);
    // erasing fails: nothing is written, and the same write works when it doesn't
    int written = f_write.count;
    f_erase.fail_at = f_erase.count + 1; f_erase.error = 0x6001;
    TEST_ASSERT_EQUAL_HEX(0x6001, esp_ota_write(handle, s_block, 4096));
    TEST_ASSERT_EQUAL(written, f_write.count);
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_write(handle, s_block, 4096));
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_abort(handle));
    // going on from where another run stopped
    faults_clear();
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_resume(p, OTA_WITH_SEQUENTIAL_WRITES, 0x8000, &handle));
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_write(handle, s_block, 16));
    TEST_ASSERT_EQUAL_HEX32(p->address + 0x8000, f_erase.calls[0].at);
    TEST_ASSERT_EQUAL_HEX32(p->address + 0x8000, f_write.calls[0].at);
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_abort(handle));
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_resume(p, 0, 0x9000, &handle));
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_write_with_offset(handle, s_block, 16, 0x9ff0));
    TEST_ASSERT_EQUAL(1, f_erase.count);
    TEST_ASSERT_EQUAL_HEX32(p->address + 0x9ff0, f_write.calls[1].at);
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_abort(handle));
    end_case();
}

TEST_CASE("ota: what begin and resume refuse", "[ota]")
{
    begin_case();
    esp_ota_handle_t handle = 0;
    const esp_partition_t *p = slot(1);
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_ARG, esp_ota_begin(NULL, 0, &handle));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_ARG, esp_ota_begin(p, 0, NULL));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_ARG, esp_ota_begin(selects(), 0, &handle));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_ARG, esp_ota_resume(NULL, 0, 0, &handle));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_ARG, esp_ota_resume(p, 0, 0, NULL));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_ARG, esp_ota_resume(p, 0, p->size + 1, &handle));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_ARG, esp_ota_resume(selects(), 0, 0, &handle));
    esp_partition_t forged = *p;
    forged.address += 4096;
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_NOT_FOUND, esp_ota_begin(&forged, 0, &handle));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_NOT_FOUND, esp_ota_resume(&forged, 0, 0, &handle));
#ifndef CONFIG_BOOTLOADER_APP_ANTI_ROLLBACK
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_ARG, esp_ota_begin(esp_ota_get_running_partition(), 0, &handle)); // the factory app is no slot
#endif
    TEST_ASSERT_EQUAL(0, handle);
    TEST_ASSERT_EQUAL(0, f_erase.count);
    // sizes that mean all of it, and one that is rounded up
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_begin(p, 0, &handle));
    TEST_ASSERT_EQUAL_HEX32(p->size, f_erase.calls[0].size);
    esp_ota_handle_t second;
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_begin(p, 4097, &second));
    TEST_ASSERT_EQUAL_HEX32(8192, f_erase.calls[1].size);
    TEST_ASSERT_EQUAL(handle + 1, second);
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_SIZE, esp_ota_begin(p, p->size + 1, &second)); // too big, and yet open
    TEST_ASSERT_EQUAL(handle + 2, second);
    f_erase.fail_at = f_erase.count + 1; f_erase.error = 0x6001;
    esp_ota_handle_t third;
    TEST_ASSERT_EQUAL_HEX(0x6001, esp_ota_begin(p, OTA_SIZE_UNKNOWN, &third));
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_abort(third));
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_abort(handle));     // the last of three in the list
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_abort(handle + 1));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_NOT_FOUND, esp_ota_abort(handle));
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_abort(second));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_NOT_FOUND, esp_ota_abort(0));
    end_case();
}

TEST_CASE("ota: writes that are refused or fail", "[ota]")
{
    begin_case();
    const esp_partition_t *p = slot(1);
    esp_ota_handle_t handle, other;
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_begin(p, 8192, &handle));
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_begin(p, 8192, &other));
    memset(s_block, 0xe9, sizeof(s_block));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_ARG, esp_ota_write(handle, NULL, 4));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_ARG, esp_ota_write(handle, NULL, 0));
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_write(handle, s_block, 0));
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_write(0x1234, s_block, 0));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_ARG, esp_ota_write(0x1234, s_block, 4));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_ARG, esp_ota_write_with_offset(handle, NULL, 4, 0));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_ARG, esp_ota_write_with_offset(0x1234, s_block, 4, 0));
    s_block[0] = 0xe8;
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_OTA_VALIDATE_FAILED, esp_ota_write(handle, s_block, 4)); // not an image
    TEST_ASSERT_EQUAL(0, f_write.count);
    s_block[0] = 0xe9;
    // a write that fails doesn't move on
    f_write.fail_at = 1; f_write.error = 0x6002;
    TEST_ASSERT_EQUAL_HEX(0x6002, esp_ota_write(handle, s_block, 100));
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_write(handle, s_block, 100));
    TEST_ASSERT_EQUAL_HEX32(p->address, f_write.calls[1].at);
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_write(handle, s_block + 1, 100)); // only the first byte of all is looked at
    TEST_ASSERT_EQUAL_HEX32(p->address + 100, f_write.calls[2].at);
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_SIZE, esp_ota_write(handle, s_block, p->size));
    f_write.fail_at = f_write.count + 1;
    TEST_ASSERT_EQUAL_HEX(0x6002, esp_ota_write_with_offset(handle, s_block, 4, 4096));
    // nothing was written to `other`, and what `handle` wrote is no image; both are closed
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_ARG, esp_ota_end(other));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_NOT_FOUND, esp_ota_end(other));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_OTA_VALIDATE_FAILED, esp_ota_end(handle));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_NOT_FOUND, esp_ota_abort(handle));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_NOT_FOUND, esp_ota_end(0x1234));
    end_case();
}

TEST_CASE("ota: an image with one bad bit, or cut short, is not booted", "[ota][timeout=60]")
{
    begin_case();
    const esp_partition_t *p = slot(1);
    uint32_t bytes = image_bytes();
    esp_ota_handle_t handle;
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_begin(p, OTA_WITH_SEQUENTIAL_WRITES, &handle));
    TEST_ASSERT_EQUAL(ESP_OK, send(handle, 0, bytes - 4096, 4096));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_OTA_VALIDATE_FAILED, esp_ota_end(handle));
    f_erase.count = 0;
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_OTA_VALIDATE_FAILED, esp_ota_set_boot_partition(p));
    TEST_ASSERT_EQUAL(0, f_erase.count);
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_resume(p, OTA_WITH_SEQUENTIAL_WRITES, bytes - 4096, &handle));
    TEST_ASSERT_EQUAL(ESP_OK, send(handle, bytes - 4096, bytes, 4096));
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_end(handle));
    uint32_t word;
    TEST_ASSERT_EQUAL(ESP_OK, esp_partition_read(p, bytes / 2 & ~3, &word, 4));
    for (int bit = 0; bit < 32; bit++) if (word >> bit & 1) { word &= ~(1u << bit); break; } // flash can lose a bit without erasing
    TEST_ASSERT_EQUAL(ESP_OK, esp_partition_write(p, bytes / 2 & ~3, &word, 4));
    if (esp_ota_set_boot_partition(p) == ESP_OK) TEST_FAIL_MESSAGE("a damaged image would boot");
    TEST_ASSERT_EQUAL_HEX32(0xffffffff, entry(0).ota_seq);
    end_case();
}

TEST_CASE("ota: power lost while otadata is written leaves the old app", "[ota]")
{
    begin_case();
    f_verify_real = false;
    const esp_partition_t *a = slot(0), *b = slot(1), *first = esp_ota_get_boot_partition();
#ifndef CONFIG_BOOTLOADER_APP_ANTI_ROLLBACK // whose slots must hold an app
    // the very first entry
    f_write.fail_at = f_write.count + 1; f_write.error = 0x6002; f_torn = 16;
    TEST_ASSERT_EQUAL_HEX(0x6002, esp_ota_set_boot_partition(b));
    TEST_ASSERT_EQUAL_PTR(first, esp_ota_get_boot_partition());
    f_write.fail_at = 0;
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_set_boot_partition(a));
    check_entry(0, 1, FRESH);
    TEST_ASSERT_EQUAL_PTR(a, esp_ota_get_boot_partition());
    // before the sector is erased, after it, and half way through the 32 bytes
    f_erase.fail_at = f_erase.count + 1; f_erase.error = 0x6001;
    TEST_ASSERT_EQUAL_HEX(0x6001, esp_ota_set_boot_partition(b));
    TEST_ASSERT_EQUAL_PTR(a, esp_ota_get_boot_partition());
    for (f_torn = 0; f_torn < 32; f_torn += 8) {
        f_write.fail_at = f_write.count + 1;
        TEST_ASSERT_EQUAL_HEX(0x6002, esp_ota_set_boot_partition(b));
        check_entry(0, 1, FRESH);
        TEST_ASSERT_EQUAL_PTR(a, esp_ota_get_boot_partition());
        TEST_ASSERT_EQUAL_HEX32(f_erase.calls[f_erase.count < 32 ? f_erase.count - 1 : 31].at, selects()->address + 4096);
    }
    f_write.fail_at = 0;
    // and then it works, in the other sector each time
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_set_boot_partition(b));
    check_entry(0, 1, FRESH); check_entry(1, 2, FRESH);
    TEST_ASSERT_EQUAL_PTR(b, esp_ota_get_boot_partition());
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_set_boot_partition(a));
    check_entry(0, 3, FRESH); check_entry(1, 2, FRESH);
    TEST_ASSERT_EQUAL_PTR(a, esp_ota_get_boot_partition());
    // the factory app: both sectors erased
    f_erase.count = 0; f_erase.fail_at = 0;
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_set_boot_partition(first));
    TEST_ASSERT_EQUAL_HEX32(0x2000, f_erase.calls[0].size);
    TEST_ASSERT_EQUAL_HEX32(0xffffffff, entry(0).ota_seq); TEST_ASSERT_EQUAL_HEX32(0xffffffff, entry(1).ota_seq);
    TEST_ASSERT_EQUAL_PTR(first, esp_ota_get_boot_partition());
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_ARG, esp_ota_set_boot_partition(selects()));
#else
    TEST_ASSERT_EQUAL_PTR(a, first);
    (void)b;
#endif
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_ARG, esp_ota_set_boot_partition(NULL));
    end_case();
}

TEST_CASE("ota: which app the entries choose", "[ota]")
{
    begin_case();
    f_verify_real = false;
    const esp_partition_t *a = slot(0), *b = slot(1), *none = esp_ota_get_boot_partition();
    esp_ota_img_states_t state = 77;
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_NOT_FOUND, esp_ota_get_state_partition(a, &state));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_ARG, esp_ota_get_state_partition(NULL, &state));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_ARG, esp_ota_get_state_partition(a, NULL));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_NOT_SUPPORTED, esp_ota_get_state_partition(selects(), &state));
    TEST_ASSERT_EQUAL(77, state);
    put_entry(0, 5, ESP_OTA_IMG_VALID);
    TEST_ASSERT_EQUAL_PTR(a, esp_ota_get_boot_partition());
    put_entry(1, 8, ESP_OTA_IMG_UNDEFINED);
    TEST_ASSERT_EQUAL_PTR(b, esp_ota_get_boot_partition());
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_get_state_partition(a, &state)); TEST_ASSERT_EQUAL(ESP_OTA_IMG_VALID, state);
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_get_state_partition(b, &state)); TEST_ASSERT_EQUAL_HEX32(ESP_OTA_IMG_UNDEFINED, state);
    // the higher one is marked bad
    put_entry(1, 8, ESP_OTA_IMG_ABORTED);
    TEST_ASSERT_EQUAL_PTR(a, esp_ota_get_boot_partition());
    TEST_ASSERT_EQUAL_PTR(b, esp_ota_get_last_invalid_partition());
    put_entry(0, 7, ESP_OTA_IMG_INVALID);
    TEST_ASSERT_EQUAL_PTR(none, esp_ota_get_boot_partition());
    TEST_ASSERT_EQUAL_PTR(a, esp_ota_get_last_invalid_partition()); // the lower of the two
    f_verify.count = 0; f_verify.fail_at = 1; f_verify.error = ESP_ERR_IMAGE_INVALID;
    TEST_ASSERT_NULL(esp_ota_get_last_invalid_partition());
    TEST_ASSERT_EQUAL(ESP_IMAGE_VERIFY_SILENT, f_verify.calls[0].size);
    // a digest that is wrong
    esp_ota_select_entry_t e = entry(0);
    e.crc = 0;
    TEST_ASSERT_EQUAL(ESP_OK, esp_partition_write(selects(), 0, &e, sizeof(e)));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_NOT_FOUND, esp_ota_get_state_partition(a, &state));
    TEST_ASSERT_EQUAL_PTR(b, esp_ota_get_last_invalid_partition());
    put_entry(1, 0xffffffff, ESP_OTA_IMG_VALID);
    TEST_ASSERT_EQUAL_PTR(none, esp_ota_get_boot_partition());
    TEST_ASSERT_NULL(esp_ota_get_last_invalid_partition());
    // numbers far along
    put_entry(0, 1001, ESP_OTA_IMG_VALID); put_entry(1, 1000, ESP_OTA_IMG_VALID);
    TEST_ASSERT_EQUAL_PTR(a, esp_ota_get_boot_partition());
#ifndef CONFIG_BOOTLOADER_APP_ANTI_ROLLBACK
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_set_boot_partition(b));
    check_entry(0, 1001, ESP_OTA_IMG_VALID); check_entry(1, 1002, FRESH);
#endif
    // otadata that can't be read
    f_map.count = 0; f_map.fail_at = 1; f_map.fail_for = 100; f_map.error = ESP_ERR_NO_MEM;
    TEST_ASSERT_NULL(esp_ota_get_boot_partition());
    TEST_ASSERT_NULL(esp_ota_get_last_invalid_partition());
    TEST_ASSERT_FALSE(esp_ota_check_rollback_is_possible());
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_NOT_FOUND, esp_ota_get_state_partition(a, &state));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_NOT_FOUND, esp_ota_mark_app_valid_cancel_rollback());
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_NOT_FOUND, esp_ota_mark_app_invalid_rollback_and_reboot());
    TEST_ASSERT_EQUAL_HEX(ESP_FAIL, esp_ota_erase_last_boot_app_partition());
    end_case();
}

TEST_CASE("ota: marking the running app, and rolling back", "[ota]")
{
    begin_case();
    f_verify_real = false;
    const esp_partition_t *a = slot(0);
    TEST_ASSERT_EQUAL_HEX(ESP_FAIL, esp_ota_mark_app_valid_cancel_rollback());
    TEST_ASSERT_EQUAL_HEX(ESP_FAIL, esp_ota_mark_app_invalid_rollback_and_reboot());
    TEST_ASSERT_FALSE(esp_ota_check_rollback_is_possible());
    put_entry(1, 6, ESP_OTA_IMG_PENDING_VERIFY);
    f_erase.count = f_write.count = 0;
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_mark_app_valid_cancel_rollback());
    check_entry(1, 6, ESP_OTA_IMG_VALID);
    TEST_ASSERT_EQUAL(1, f_erase.count); TEST_ASSERT_EQUAL(1, f_write.count);
#ifdef CONFIG_BOOTLOADER_APP_ANTI_ROLLBACK
    TEST_ASSERT_EQUAL(1, f_burnt);
    TEST_ASSERT_EQUAL(esp_app_get_description()->secure_version, f_secure_version);
#else
    TEST_ASSERT_EQUAL(0, f_burnt);
#endif
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_mark_app_valid_cancel_rollback()); // already
    TEST_ASSERT_EQUAL(1, f_erase.count);
    put_entry(1, 6, ESP_OTA_IMG_PENDING_VERIFY);
    f_erase.fail_at = f_erase.count + 1; f_erase.error = 0x6001; f_burnt = 0;
    TEST_ASSERT_EQUAL_HEX(0x6001, esp_ota_mark_app_valid_cancel_rollback());
    TEST_ASSERT_EQUAL(0, f_burnt);
    check_entry(1, 6, ESP_OTA_IMG_PENDING_VERIFY);
    // no other entry: the factory app is what is left, if it is any good
#ifdef CONFIG_BOOTLOADER_APP_ANTI_ROLLBACK
    TEST_ASSERT_FALSE(esp_ota_check_rollback_is_possible());
#else
    TEST_ASSERT_TRUE(esp_ota_check_rollback_is_possible());
#endif
    f_verify.count = 0; f_verify.fail_at = 1; f_verify.fail_for = 2; f_verify.error = ESP_ERR_IMAGE_INVALID;
    TEST_ASSERT_FALSE(esp_ota_check_rollback_is_possible());
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_OTA_ROLLBACK_FAILED, esp_ota_mark_app_invalid_rollback_and_reboot());
    check_entry(1, 6, ESP_OTA_IMG_PENDING_VERIFY);
#ifndef CONFIG_BOOTLOADER_APP_ANTI_ROLLBACK // where slot 0 holds the running app; it has a case of its own
    // the other slot
    put_entry(0, 5, ESP_OTA_IMG_VALID);
    f_verify.fail_at = 0; f_verify.count = 0;
    TEST_ASSERT_EQUAL(ESP_OK, esp_partition_erase_range(a, 0, 4096));
    TEST_ASSERT_TRUE(esp_ota_check_rollback_is_possible());
    TEST_ASSERT_EQUAL_HEX32(a->address, f_verify.calls[0].at);
    f_verify.count = 0; f_verify.fail_at = 1;
    TEST_ASSERT_FALSE(esp_ota_check_rollback_is_possible());
    f_verify.fail_at = 0;
    f_write.count = 0; f_write.fail_at = 1; f_write.error = 0x6002;
    TEST_ASSERT_EQUAL_HEX(0x6002, esp_ota_mark_app_invalid_rollback_and_reboot());
    f_write.fail_at = 0;
    put_entry(1, 6, ESP_OTA_IMG_PENDING_VERIFY);
    f_restart_armed = true;
    if (setjmp(f_restart) == 0) {
        esp_ota_mark_app_invalid_rollback_and_reboot();
        TEST_FAIL_MESSAGE("no restart");
    }
    f_restart_armed = false;
    check_entry(1, 6, ESP_OTA_IMG_INVALID);
    TEST_ASSERT_EQUAL_PTR(a, esp_ota_get_boot_partition());
#else
    (void)a;
#endif
    end_case();
}

#ifdef CONFIG_BOOTLOADER_APP_ANTI_ROLLBACK
TEST_CASE("ota: an app older than the eFuses allow", "[ota]")
{
    begin_case();
    const esp_partition_t *b = slot(1);
    TEST_ASSERT_EQUAL(ESP_OK, esp_partition_copy(b, 0, slot(0), 0, 4096));
    f_verify_real = false;
    put_entry(0, 3, ESP_OTA_IMG_VALID); put_entry(1, 2, ESP_OTA_IMG_VALID);
    TEST_ASSERT_TRUE(esp_ota_check_rollback_is_possible());
    f_secure_version = 1; // the app's is 0
    TEST_ASSERT_FALSE(esp_ota_check_rollback_is_possible());
    f_erase.count = 0; f_erase.fail_at = 1; f_erase.error = 0x6001;
    TEST_ASSERT_EQUAL_HEX(0x6001, esp_ota_set_boot_partition(b));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_OTA_SMALL_SEC_VER, esp_ota_set_boot_partition(b));
    TEST_ASSERT_EQUAL_HEX32(b->address, f_erase.calls[1].at); TEST_ASSERT_EQUAL_HEX32(b->size, f_erase.calls[1].size);
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_NOT_FOUND, esp_ota_set_boot_partition(b)); // no description now
    f_secure_version = 0;
    TEST_ASSERT_FALSE(esp_ota_check_rollback_is_possible());
    check_entry(0, 3, ESP_OTA_IMG_VALID); check_entry(1, 2, ESP_OTA_IMG_VALID);
    end_case();
}
#else
TEST_CASE("ota: erasing the app that ran before", "[ota]")
{
    begin_case();
    const esp_partition_t *a = slot(0), *b = slot(1);
    TEST_ASSERT_EQUAL_HEX(ESP_FAIL, esp_ota_erase_last_boot_app_partition());
    put_entry(0, 1, ESP_OTA_IMG_VALID);
    TEST_ASSERT_EQUAL_HEX(ESP_FAIL, esp_ota_erase_last_boot_app_partition());
    put_entry(1, 2, ESP_OTA_IMG_VALID);
    f_erase.count = 0;
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_erase_last_boot_app_partition());
    TEST_ASSERT_EQUAL(2, f_erase.count);
    TEST_ASSERT_EQUAL_HEX32(a->address, f_erase.calls[0].at); TEST_ASSERT_EQUAL_HEX32(a->size, f_erase.calls[0].size);
    TEST_ASSERT_EQUAL_HEX32(selects()->address, f_erase.calls[1].at);
    TEST_ASSERT_EQUAL_HEX32(0xffffffff, entry(0).ota_seq);
    check_entry(1, 2, ESP_OTA_IMG_VALID);
    put_entry(0, 4, ESP_OTA_IMG_VALID);
    f_erase.count = 0; f_erase.fail_at = 1; f_erase.error = 0x6001;
    TEST_ASSERT_EQUAL_HEX(0x6001, esp_ota_erase_last_boot_app_partition()); // the app
    TEST_ASSERT_EQUAL_HEX32(b->address, f_erase.calls[0].at);
    check_entry(1, 2, ESP_OTA_IMG_VALID);
    f_erase.count = 0; f_erase.fail_at = 2;
    TEST_ASSERT_EQUAL_HEX(0x6001, esp_ota_erase_last_boot_app_partition()); // its entry
    check_entry(1, 2, ESP_OTA_IMG_VALID);
    end_case();
}
#endif

TEST_CASE("ota: descriptions of the app and the bootloader", "[ota]")
{
    begin_case();
    esp_app_desc_t app;
    esp_bootloader_desc_t boot;
    const esp_partition_t *b = slot(1);
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_ARG, esp_ota_get_partition_description(NULL, &app));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_ARG, esp_ota_get_partition_description(b, NULL));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_NOT_SUPPORTED, esp_ota_get_partition_description(selects(), &app));
    TEST_ASSERT_EQUAL(ESP_OK, esp_partition_erase_range(b, 0, 4096));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_NOT_FOUND, esp_ota_get_partition_description(b, &app));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_ARG, esp_ota_get_bootloader_description(NULL, NULL));
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_get_bootloader_description(NULL, &boot));
    TEST_ASSERT_EQUAL(80, boot.magic_byte);
    TEST_ASSERT_EQUAL(0, strncmp(boot.idf_ver, "v5.4", 4));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_NOT_FOUND, esp_ota_get_bootloader_description(b, &boot));
    esp_partition_t small = *b;
    small.size = 40;
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_SIZE, esp_ota_get_bootloader_description(&small, &boot));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_SIZE, esp_ota_get_partition_description(&small, &app));
    end_case();
}

TEST_CASE("ota: with flash encryption on, writes go in blocks of 16", "[ota]")
{
    begin_case();
    const esp_partition_t *p = slot(1);
    f_encryption = true; f_verify_real = false;
    esp_ota_handle_t handle;
    uint8_t in[200], out[208];
    for (int i = 0; i < 200; i++) in[i] = i ^ 0xe9;
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_begin(p, 4096, &handle));
    const int sizes[] = { 5, 3, 7, 1, 16, 20, 11, 1, 37, 99 }; // 200
    int at = 0;
    for (int i = 0; i < 10; at += sizes[i++]) TEST_ASSERT_EQUAL(ESP_OK, esp_ota_write(handle, in + at, sizes[i]));
    TEST_ASSERT_EQUAL(200, at);
    for (int i = 0; i < f_write.count; i++) TEST_ASSERT_EQUAL(0, f_write.calls[i].at % 16 + f_write.calls[i].size % 16);
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_end(handle));
    TEST_ASSERT_EQUAL(ESP_OK, esp_partition_read(p, 0, out, 208));
    TEST_ASSERT_EQUAL_HEX8_ARRAY(in, out, 200);
    for (int i = 200; i < 208; i++) TEST_ASSERT_EQUAL_HEX8(0xff, out[i]); // what was held before is wiped
    // one short block alone is filled up with zeros
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_begin(p, 4096, &handle));
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_write(handle, in, 5));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_ARG, esp_ota_end(handle)); // all of it held, so none counts as written
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_begin(p, 4096, &handle));
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_write(handle, in, 21));
    f_write.fail_at = f_write.count + 1; f_write.error = 0x6002;
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_STATE, esp_ota_end(handle));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_NOT_FOUND, esp_ota_end(handle));
    f_write.fail_at = 0;
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_begin(p, 4096, &handle));
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_write(handle, in, 21));
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_end(handle));
    TEST_ASSERT_EQUAL(ESP_OK, esp_partition_read(p, 16, out, 16));
    TEST_ASSERT_EQUAL_HEX8_ARRAY(in + 16, out, 5);
    for (int i = 5; i < 16; i++) TEST_ASSERT_EQUAL_HEX8(0, out[i]);
    // the held block fails to go out
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_begin(p, 4096, &handle));
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_write(handle, in, 10));
    f_write.fail_at = f_write.count + 1;
    TEST_ASSERT_EQUAL_HEX(0x6002, esp_ota_write(handle, in + 10, 30));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_ARG, esp_ota_write_with_offset(handle, in, 17, 0));
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_write_with_offset(handle, in, 32, 1024));
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_abort(handle));
    end_case();
}

TEST_CASE("ota: no memory for an update", "[ota]")
{
    begin_case();
    esp_ota_handle_t handle = 0;
    const esp_partition_t *p = slot(1);
    void *held = NULL, **block, *iterator = heap_caps_malloc(20, MALLOC_CAP_8BIT);
    for (size_t size = 65536; size >= 16;) {
        block = heap_caps_malloc(size, MALLOC_CAP_8BIT);
        if (block) { *block = held; held = block; } else size /= 2;
    }
    free(iterator); // room for the one that finds the partition, and no more
    esp_err_t err[2] = { esp_ota_begin(p, 4096, &handle), esp_ota_resume(p, 0, 0, &handle) };
    while (held) { block = held; held = *block; free(block); }
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_NO_MEM, err[0]);
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_NO_MEM, err[1]);
    TEST_ASSERT_EQUAL(0, handle);
    end_case();
}

/* Which app is running is asked once and remembered, so telling another tale takes a fresh start. */
static void start_over(void) { faults_clear(); esp_restart(); }
static void from_a_slot(void)
{
    const esp_partition_t *a = slot(0), *b = slot(1);
    f_running_at = a->address + a->size - 1;
    TEST_ASSERT_EQUAL_PTR(a, esp_ota_get_running_partition());
    f_running_at = b->address;
    TEST_ASSERT_EQUAL_PTR(a, esp_ota_get_running_partition());
    esp_ota_handle_t handle = 0;
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_OTA_PARTITION_CONFLICT, esp_ota_begin(a, 0, &handle));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_OTA_PARTITION_CONFLICT, esp_ota_resume(a, 0, 0, &handle));
    TEST_ASSERT_EQUAL_PTR(b, esp_ota_get_next_update_partition(NULL));
    TEST_ASSERT_EQUAL_PTR(b, esp_ota_get_next_update_partition(a));
    TEST_ASSERT_EQUAL_PTR(a, esp_ota_get_next_update_partition(b));
#ifndef CONFIG_BOOTLOADER_APP_ANTI_ROLLBACK
    TEST_ASSERT_EQUAL_PTR(a, esp_ota_get_next_update_partition(esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_FACTORY, NULL)));
#endif
    put_entry(0, 1, ESP_OTA_IMG_PENDING_VERIFY); // the running one has yet to say it works
#ifdef CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_OTA_ROLLBACK_INVALID_STATE, esp_ota_begin(b, 4096, &handle));
#else
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_begin(b, 4096, &handle));
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_abort(handle));
#endif
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_resume(b, 4096, 0, &handle));
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_abort(handle));
    put_entry(0, 1, ESP_OTA_IMG_VALID);
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_begin(b, 4096, &handle));
    TEST_ASSERT_EQUAL(ESP_OK, esp_ota_abort(handle));
    // the app that ran before is the running one: it stays
    put_entry(1, 2, ESP_OTA_IMG_VALID);
    f_erase.count = 0;
    TEST_ASSERT_EQUAL_HEX(ESP_FAIL, esp_ota_erase_last_boot_app_partition());
    TEST_ASSERT_EQUAL(0, f_erase.count);
    end_case();
    start_over();
}
static void started_over(void) { }
TEST_CASE_MULTIPLE_STAGES("ota: from an app that runs in a slot", "[ota][reset=SW_CPU_RESET, SW_CPU_RESET]", start_over, from_a_slot, started_over);
