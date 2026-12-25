#include <stdlib.h>
#include <string.h>
#include "esp_flash.h"
#include "esp_flash_partitions.h"
#include "esp_heap_caps.h"
#include "esp_partition.h"
#include "esp_rom_md5.h"
#include "esp_system.h"
#include "faults.h"
#include "sdkconfig.h"
#include "spi_flash_mmap.h"
#include "unity.h"

#ifndef CONFIG_BOOTLOADER_APP_ANTI_ROLLBACK // whose table has none of these partitions
#define ANY_T ESP_PARTITION_TYPE_ANY
#define ANY_S ESP_PARTITION_SUBTYPE_ANY

static const esp_partition_t *named(const char *label) { const esp_partition_t *p = esp_partition_find_first(ANY_T, ANY_S, label); TEST_ASSERT_NOT_NULL(p); return p; }
static int count(esp_partition_type_t type, esp_partition_subtype_t subtype, const char *label)
{
    int n = 0;
    for (esp_partition_iterator_t it = esp_partition_find(type, subtype, label); it; it = esp_partition_next(it)) n++;
    return n;
}

TEST_CASE("partition: a search finds what the table holds, in its order", "[partition]")
{
    const char *order[] = { "otadata", "factory", "ota_0", "ota_1", "small", "sixteen_letters_", "frozen", "keys", "marked" };
    int n = 0;
    uint32_t last = 0;
    for (esp_partition_iterator_t it = esp_partition_find(ANY_T, ANY_S, NULL); it; it = esp_partition_next(it), n++) {
        const esp_partition_t *p = esp_partition_get(it);
        TEST_ASSERT_EQUAL_STRING(order[n], p->label);
        TEST_ASSERT_GREATER_THAN(last, p->address);
        TEST_ASSERT_EQUAL(4096, p->erase_size);
        TEST_ASSERT_EQUAL_PTR(esp_flash_default_chip, p->flash_chip);
        TEST_ASSERT_FALSE(p->encrypted);
        TEST_ASSERT_EQUAL(strcmp(p->label, "frozen") == 0, p->readonly);
        last = p->address;
    }
    TEST_ASSERT_EQUAL(9, n);
    TEST_ASSERT_EQUAL(3, count(ESP_PARTITION_TYPE_APP, ANY_S, NULL));
    TEST_ASSERT_EQUAL(6, count(ESP_PARTITION_TYPE_DATA, ANY_S, NULL));
    TEST_ASSERT_EQUAL(1, count(ESP_PARTITION_TYPE_DATA, 0x41, NULL));
    TEST_ASSERT_EQUAL(1, count(ANY_T, ANY_S, "sixteen_letters_"));
    TEST_ASSERT_EQUAL(0, count(ANY_T, ANY_S, "sixteen_letters"));
    TEST_ASSERT_EQUAL(0, count(ESP_PARTITION_TYPE_APP, ANY_S, "small"));
    TEST_ASSERT_EQUAL(0, count(ESP_PARTITION_TYPE_BOOTLOADER, ANY_S, NULL));
    // a subtype means nothing without its type
    TEST_ASSERT_NULL(esp_partition_find(ANY_T, ESP_PARTITION_SUBTYPE_APP_OTA_0, NULL));
    TEST_ASSERT_NULL(esp_partition_find_first(ANY_T, ESP_PARTITION_SUBTYPE_APP_OTA_0, NULL));
    TEST_ASSERT_EQUAL_HEX32(0xf0000, esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_OTA_1, NULL)->address);
    esp_partition_iterator_release(NULL);
}

TEST_CASE("partition: verify wants the same place, size, chip and label", "[partition]")
{
    const esp_partition_t *p = named("small");
    esp_partition_t copy = *p;
    TEST_ASSERT_EQUAL_PTR(p, esp_partition_verify(p));
    TEST_ASSERT_EQUAL_PTR(p, esp_partition_verify(&copy));
    copy.label[0] = 0;
    TEST_ASSERT_EQUAL_PTR(p, esp_partition_verify(&copy));
    copy.label[0] = 'x';
    TEST_ASSERT_NULL(esp_partition_verify(&copy));
    copy = *p; copy.size += 4096; TEST_ASSERT_NULL(esp_partition_verify(&copy));
    copy = *p; copy.address += 4096; TEST_ASSERT_NULL(esp_partition_verify(&copy));
    copy = *p; copy.encrypted = true; TEST_ASSERT_NULL(esp_partition_verify(&copy));
    copy = *p; copy.flash_chip = NULL; TEST_ASSERT_NULL(esp_partition_verify(&copy));
    copy = *p; copy.type = ESP_PARTITION_TYPE_APP; TEST_ASSERT_NULL(esp_partition_verify(&copy));
    copy = *p; copy.readonly = true; TEST_ASSERT_EQUAL_PTR(p, esp_partition_verify(&copy));
}

TEST_CASE("partition: registering and taking out an external one", "[partition]")
{
    const esp_partition_t *out = (void *)1;
    uint32_t size = esp_flash_default_chip->size;
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_SIZE, esp_partition_register_external(NULL, size - 4096, 8192, "x", 0x40, 1, &out));
    TEST_ASSERT_NULL(out);
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_ARG, esp_partition_register_external(NULL, 0x17f000, 0x2000, "x", 0x40, 1, &out));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_ARG, esp_partition_register_external(NULL, 0x16c000, 0x1001, "x", 0x40, 1, NULL));
    TEST_ASSERT_NULL(out);
    TEST_ASSERT_EQUAL(ESP_OK, esp_partition_register_external(NULL, 0x200000, 0x10000, "a label of more than 16", 0x40, 1, &out));
    TEST_ASSERT_NOT_NULL(out);
    TEST_ASSERT_EQUAL_STRING("a label of more ", out->label);
    TEST_ASSERT_EQUAL_PTR(esp_flash_default_chip, out->flash_chip);
    TEST_ASSERT_EQUAL(4096, out->erase_size);
    TEST_ASSERT_FALSE(out->encrypted || out->readonly);
    TEST_ASSERT_EQUAL(10, count(ANY_T, ANY_S, NULL));
    TEST_ASSERT_EQUAL_PTR(out, esp_partition_find_first(0x40, 1, NULL));
    // next to it is fine, over it is not
    const esp_partition_t *beside = NULL;
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_ARG, esp_partition_register_external(NULL, 0x20f000, 0x2000, "y", 0x40, 2, &beside));
    TEST_ASSERT_EQUAL(ESP_OK, esp_partition_register_external(esp_flash_default_chip, 0x210000, 0x1000, "y", 0x40, 2, &beside));
    TEST_ASSERT_EQUAL(ESP_OK, esp_partition_deregister_external(out));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_NOT_FOUND, esp_partition_deregister_external(out));
    TEST_ASSERT_EQUAL_PTR(beside, esp_partition_find_first(0x40, ANY_S, NULL));
    TEST_ASSERT_EQUAL(ESP_OK, esp_partition_deregister_external(beside));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_ARG, esp_partition_deregister_external(named("small")));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_NOT_FOUND, esp_partition_deregister_external(NULL));
    // another chip has addresses of its own
    esp_flash_t other = { .size = 0x100000 };
    TEST_ASSERT_EQUAL(ESP_OK, esp_partition_register_external(&other, 0x10000, 0x10000, "other", 0x40, 3, &out));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_SIZE, esp_partition_register_external(&other, 0x100000, 0x1000, "other", 0x40, 3, &beside));
    TEST_ASSERT_EQUAL(ESP_OK, esp_partition_deregister_external(out));
    TEST_ASSERT_EQUAL(9, count(ANY_T, ANY_S, NULL));
}

TEST_CASE("partition: every access keeps to its partition", "[partition]")
{
    const esp_partition_t *p = named("small"), *frozen = named("frozen");
    uint32_t word = 0;
    const void *at;
    esp_partition_mmap_handle_t handle;
    faults_clear();
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_ARG, esp_partition_read(p, p->size + 1, &word, 0));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_SIZE, esp_partition_read(p, p->size - 2, &word, 4));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_SIZE, esp_partition_read(p, 4, &word, 0xfffffffe));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_ARG, esp_partition_read_raw(p, p->size + 1, &word, 0));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_SIZE, esp_partition_read_raw(p, p->size - 2, &word, 4));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_ARG, esp_partition_write(p, p->size + 1, &word, 0));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_SIZE, esp_partition_write(p, p->size - 2, &word, 4));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_ARG, esp_partition_write_raw(p, p->size + 1, &word, 0));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_SIZE, esp_partition_write_raw(p, p->size - 2, &word, 4));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_ARG, esp_partition_erase_range(p, p->size + 4096, 0));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_SIZE, esp_partition_erase_range(p, p->size - 4096, 8192));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_SIZE, esp_partition_erase_range(p, 0, 100));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_ARG, esp_partition_erase_range(p, 100, 4096));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_ARG, esp_partition_mmap(p, p->size + 1, 0, ESP_PARTITION_MMAP_DATA, &at, &handle));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_SIZE, esp_partition_mmap(p, 4096, p->size, ESP_PARTITION_MMAP_DATA, &at, &handle));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_NOT_ALLOWED, esp_partition_write(frozen, 0, &word, 4));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_NOT_ALLOWED, esp_partition_write_raw(frozen, frozen->size + 1, &word, 4));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_NOT_ALLOWED, esp_partition_erase_range(frozen, 1, 1));
    TEST_ASSERT_EQUAL(ESP_OK, esp_partition_read(frozen, 0, &word, 4));
    TEST_ASSERT_EQUAL(0, f_erase.count + f_write.count + f_map.count);
    TEST_ASSERT_EQUAL(4096, esp_partition_get_main_flash_sector_size());
    esp_partition_t elsewhere = *p;
    elsewhere.flash_chip = NULL;
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_NOT_SUPPORTED, esp_partition_mmap(&elsewhere, 0, 4096, ESP_PARTITION_MMAP_DATA, &at, &handle));
}

static void fill(const esp_partition_t *p, uint32_t seed)
{
    uint32_t block[256];
    TEST_ASSERT_EQUAL(ESP_OK, esp_partition_erase_range(p, 0, p->size));
    for (uint32_t at = 0; at < p->size; at += sizeof(block)) {
        for (int i = 0; i < 256; i++) block[i] = (at + 4 * i) * 2654435761u + seed;
        TEST_ASSERT_EQUAL(ESP_OK, esp_partition_write(p, at, block, sizeof(block)));
    }
}
static uint32_t word_at(uint32_t at, uint32_t seed) { return at * 2654435761u + seed; }

TEST_CASE("partition: what is written is read back, and mapped at any offset", "[partition]")
{
    const esp_partition_t *p = named("small"); // crosses from one page of the cache to the next
    fill(p, 7);
    uint32_t word;
    TEST_ASSERT_EQUAL(ESP_OK, esp_partition_read(p, 0x5ffc, &word, 4));
    TEST_ASSERT_EQUAL_HEX32(word_at(0x5ffc, 7), word);
    TEST_ASSERT_EQUAL(ESP_OK, esp_partition_read_raw(p, 0x3004, &word, 4));
    TEST_ASSERT_EQUAL_HEX32(word_at(0x3004, 7), word);
    const uint32_t *at;
    esp_partition_mmap_handle_t handle;
    faults_clear();
    TEST_ASSERT_EQUAL(ESP_OK, esp_partition_mmap(p, 0x2ff0, 0x100, ESP_PARTITION_MMAP_DATA, (const void **)&at, &handle));
    TEST_ASSERT_EQUAL_HEX32(p->address & ~0xffff, f_map.calls[0].at);
    TEST_ASSERT_EQUAL_HEX32(0xfff0 + 0x100, f_map.calls[0].size);
    for (int i = 0; i < 64; i++) TEST_ASSERT_EQUAL_HEX32(word_at(0x2ff0 + 4 * i, 7), at[i]);
    esp_partition_munmap(handle);
    const esp_partition_t *off = named("marked");
    uint32_t mark = 0x12345678;
    TEST_ASSERT_EQUAL(ESP_OK, esp_partition_erase_range(off, 0, off->size));
    TEST_ASSERT_EQUAL(ESP_OK, esp_partition_write_raw(off, 8, &mark, 4));
    TEST_ASSERT_EQUAL(ESP_OK, esp_partition_mmap(off, 8, 4, ESP_PARTITION_MMAP_DATA, (const void **)&at, &handle));
    TEST_ASSERT_EQUAL_HEX32(mark, *at);
    esp_partition_munmap(handle);
    f_map.fail_at = f_map.count + 1; f_map.error = ESP_ERR_NO_MEM;
    at = (void *)4;
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_NO_MEM, esp_partition_mmap(off, 8, 4, ESP_PARTITION_MMAP_DATA, (const void **)&at, &handle));
    TEST_ASSERT_EQUAL_PTR(4, at);
}

TEST_CASE("partition: copying, and every way it fails", "[partition][timeout=60]")
{
    const esp_partition_t *a = named("small"), *b = named("sixteen_letters_");
    fill(a, 1); fill(b, 2);
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_ARG, esp_partition_copy(a, 0, a, 0, 4));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_ARG, esp_partition_copy(NULL, 0, a, 0, 4));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_ARG, esp_partition_copy(a, 0, NULL, 0, 4));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_SIZE, esp_partition_copy(b, 0, a, a->size + 1, 4));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_SIZE, esp_partition_copy(b, b->size + 1, a, 0, 4));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_SIZE, esp_partition_copy(b, 0, a, 4, a->size));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_SIZE, esp_partition_copy(b, 4096, a, 0, a->size));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_INVALID_SIZE, esp_partition_copy(b, 4096, a, 4096, 0xfffffffe));
    esp_partition_t elsewhere = *a;
    elsewhere.flash_chip = NULL;
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_NOT_SUPPORTED, esp_partition_copy(b, 0, &elsewhere, 0, 4));
    uint32_t word;
    // part of it, to another offset: the sectors it lands in are erased, no more
    TEST_ASSERT_EQUAL(ESP_OK, esp_partition_copy(b, 0x3000, a, 0x104, 0x1008));
    TEST_ASSERT_EQUAL(ESP_OK, esp_partition_read(b, 0x2ffc, &word, 4)); TEST_ASSERT_EQUAL_HEX32(word_at(0x2ffc, 2), word);
    TEST_ASSERT_EQUAL(ESP_OK, esp_partition_read(b, 0x3000, &word, 4)); TEST_ASSERT_EQUAL_HEX32(word_at(0x104, 1), word);
    TEST_ASSERT_EQUAL(ESP_OK, esp_partition_read(b, 0x4004, &word, 4)); TEST_ASSERT_EQUAL_HEX32(word_at(0x1108, 1), word);
    TEST_ASSERT_EQUAL(ESP_OK, esp_partition_read(b, 0x4008, &word, 4)); TEST_ASSERT_EQUAL_HEX32(0xffffffff, word);
    TEST_ASSERT_EQUAL(ESP_OK, esp_partition_read(b, 0x5000, &word, 4)); TEST_ASSERT_EQUAL_HEX32(word_at(0x5000, 2), word);
    // erasing or writing fails
    faults_clear(); f_erase.fail_at = 1; f_erase.error = 0x6001;
    TEST_ASSERT_EQUAL_HEX(0x6001, esp_partition_copy(b, 0, a, 0, SIZE_MAX));
    TEST_ASSERT_EQUAL_HEX32(b->size, f_erase.calls[0].size);
    TEST_ASSERT_EQUAL(0, f_write.count);
    faults_clear(); f_write.fail_at = 1; f_write.error = 0x6002;
    TEST_ASSERT_EQUAL_HEX(0x6002, esp_partition_copy(b, 0, a, 0, 0x1000));
    TEST_ASSERT_EQUAL(1, f_write.count);
    // mapping never works, and then only the third time
    faults_clear(); f_map.fail_at = 1; f_map.fail_for = 100; f_map.error = ESP_ERR_NO_MEM;
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_NO_MEM, esp_partition_copy(b, 0, a, 0, 0x1000));
    TEST_ASSERT_EQUAL(3, f_map.count);
    faults_clear();
    TEST_ASSERT_FALSE(esp_partition_check_identity(a, b));
    faults_clear(); f_map.fail_at = 1; f_map.fail_for = 2; f_map.error = ESP_ERR_NO_MEM;
    TEST_ASSERT_EQUAL(ESP_OK, esp_partition_copy(b, 0, a, 0, SIZE_MAX));
    TEST_ASSERT_EQUAL(3, f_map.count);
    faults_clear();
    TEST_ASSERT_TRUE(esp_partition_check_identity(a, b));
    uint8_t sha[32], again[32];
    TEST_ASSERT_EQUAL(ESP_OK, esp_partition_get_sha256(a, sha));
    TEST_ASSERT_EQUAL(ESP_OK, esp_partition_get_sha256(a, again));
    TEST_ASSERT_EQUAL_HEX8_ARRAY(sha, again, 32);
}

TEST_CASE("partition: which regions of the main flash are safe", "[partition]")
{
    const esp_partition_t *frozen = named("frozen"), *running = named("factory");
    TEST_ASSERT_TRUE(esp_partition_is_flash_region_writable(frozen->address - 4096, 4096));
    TEST_ASSERT_FALSE(esp_partition_is_flash_region_writable(frozen->address - 4096, 4097));
    TEST_ASSERT_FALSE(esp_partition_is_flash_region_writable(frozen->address, 1));
    TEST_ASSERT_FALSE(esp_partition_is_flash_region_writable(frozen->address + frozen->size - 1, 1));
    TEST_ASSERT_TRUE(esp_partition_is_flash_region_writable(frozen->address + frozen->size, 1));
    TEST_ASSERT_FALSE(esp_partition_main_flash_region_safe(0, 4));
    TEST_ASSERT_FALSE(esp_partition_main_flash_region_safe(CONFIG_PARTITION_TABLE_OFFSET + 0xc00, 4));
    TEST_ASSERT_TRUE(esp_partition_main_flash_region_safe(CONFIG_PARTITION_TABLE_OFFSET + 0xc01, 4));
    TEST_ASSERT_TRUE(esp_partition_main_flash_region_safe(running->address - 4, 4));
    TEST_ASSERT_FALSE(esp_partition_main_flash_region_safe(running->address - 4, 5));
    TEST_ASSERT_FALSE(esp_partition_main_flash_region_safe(running->address, 4));
    TEST_ASSERT_FALSE(esp_partition_main_flash_region_safe(running->address + running->size - 1, 4));
    TEST_ASSERT_TRUE(esp_partition_main_flash_region_safe(running->address + running->size, 4));
}

/* The table is read again only after esp_partition_unload_all(), which leaves esp_ota_get_running_partition() with a pointer into freed
 * memory. So the cases that do it restart the chip at the end. */
static void restart(void) { faults_clear(); esp_restart(); }
static void restarted(void) { }

static void encrypted_flash(void)
{
    esp_partition_unload_all();
    f_encryption = true;
    TEST_ASSERT_TRUE(named("factory")->encrypted && named("ota_0")->encrypted && named("otadata")->encrypted);
    TEST_ASSERT_TRUE(named("keys")->encrypted && named("marked")->encrypted);
    TEST_ASSERT_FALSE(named("small")->encrypted || named("frozen")->encrypted);
    const esp_partition_t *p = named("ota_1"), *out;
    TEST_ASSERT_EQUAL(ESP_OK, esp_partition_register_external(NULL, 0x200000, 0x1000, "x", ESP_PARTITION_TYPE_APP, 5, &out));
    TEST_ASSERT_TRUE(out->encrypted);
    TEST_ASSERT_EQUAL(ESP_OK, esp_partition_deregister_external(out));
    esp_flash_t other = { .size = 0x100000 };
    TEST_ASSERT_EQUAL(ESP_OK, esp_partition_register_external(&other, 0, 0x1000, "x", ESP_PARTITION_TYPE_APP, 5, &out));
    TEST_ASSERT_FALSE(out->encrypted);
    TEST_ASSERT_EQUAL(ESP_OK, esp_partition_deregister_external(out));
    uint32_t in[8] = { 1, 2, 3, 4, 5, 6, 7, 8 }, back[8] = { 0 };
    TEST_ASSERT_EQUAL(ESP_OK, esp_partition_erase_range(p, 0, 4096));
    TEST_ASSERT_EQUAL(0, f_write_encrypted.count);
    f_write.count = f_map.count = 0;
    TEST_ASSERT_EQUAL(ESP_OK, esp_partition_write(p, 32, in, 32));
    TEST_ASSERT_EQUAL(1, f_write_encrypted.count);
    TEST_ASSERT_EQUAL(0, f_write.count);
    TEST_ASSERT_EQUAL_HEX32(p->address + 32, f_write_encrypted.calls[0].at);
    TEST_ASSERT_EQUAL(ESP_OK, esp_partition_read(p, 32, back, 32));
    TEST_ASSERT_EQUAL(1, f_map.count); // only the cache decrypts
    TEST_ASSERT_EQUAL_HEX32_ARRAY(in, back, 8);
    TEST_ASSERT_EQUAL(ESP_OK, esp_partition_read_raw(p, 32, back, 32));
    TEST_ASSERT_EQUAL(ESP_OK, esp_partition_write_raw(p, 64, in, 32));
    TEST_ASSERT_EQUAL(1, f_map.count);
    TEST_ASSERT_EQUAL(1, f_write.count);
    f_map.fail_at = 2; f_map.error = ESP_ERR_NO_MEM;
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_NO_MEM, esp_partition_read(p, 32, back, 32));
    esp_partition_t elsewhere = *p;
    elsewhere.flash_chip = &other;
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_NOT_SUPPORTED, esp_partition_read(&elsewhere, 0, back, 32));
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_NOT_SUPPORTED, esp_partition_write(&elsewhere, 0, in, 32));
    restart();
}
TEST_CASE_MULTIPLE_STAGES("partition: with flash encryption on", "[partition][reset=SW_CPU_RESET]", encrypted_flash, restarted);

static uint8_t s_table[4096] __attribute__((aligned(4)));
static void sign(int entries)
{
    md5_context_t md5;
    memset(s_table + 32 * entries, 0xff, 32);
    s_table[32 * entries] = s_table[32 * entries + 1] = 0xeb;
    esp_rom_md5_init(&md5); esp_rom_md5_update(&md5, s_table, 32 * entries); esp_rom_md5_final(s_table + 32 * entries + 16, &md5);
}
static void bad_table(void)
{
    esp_partition_unload_all();
    faults_clear(); f_map.fail_at = 1; f_map.error = ESP_ERR_NO_MEM;
    TEST_ASSERT_NULL(esp_partition_find(ANY_T, ANY_S, NULL));
    const esp_partition_t *out = NULL;
    f_map.count = 0;
    TEST_ASSERT_EQUAL_HEX(ESP_ERR_NO_MEM, esp_partition_register_external(NULL, 0x200000, 0x1000, "x", 0x40, 1, &out));
    TEST_ASSERT_EQUAL(ESP_OK, esp_flash_read(NULL, s_table, CONFIG_PARTITION_TABLE_OFFSET, sizeof(s_table)));
    f_table = s_table;
    TEST_ASSERT_EQUAL(9, count(ANY_T, ANY_S, NULL));
    // one bit of an entry, one of the digest, no digest, no table
    size_t before = 0;
    for (int bad = 0; bad < 4; bad++) {
        esp_partition_unload_all();
        TEST_ASSERT_EQUAL(ESP_OK, esp_flash_read(NULL, s_table, CONFIG_PARTITION_TABLE_OFFSET, sizeof(s_table)));
        if (bad == 0) s_table[5] ^= 1;
        if (bad == 1) s_table[32 * 9 + 31] ^= 0x80;
        if (bad == 2) memset(s_table + 32 * 9, 0xff, 32);
        if (bad == 3) memset(s_table, 0xff, sizeof(s_table));
        TEST_ASSERT_NULL(esp_partition_find(ANY_T, ANY_S, NULL));
        TEST_ASSERT_NULL(esp_partition_find_first(ANY_T, ANY_S, NULL));
        // what was made of a bad table is freed
        if (bad) TEST_ASSERT_EQUAL(before, heap_caps_get_free_size(MALLOC_CAP_8BIT));
        before = heap_caps_get_free_size(MALLOC_CAP_8BIT);
    }
    // a label of one letter with rubbish after its zero, one of 16, and flags of both kinds
    memset(s_table, 0xff, sizeof(s_table));
    esp_partition_info_t *e = (void *)s_table;
    e[0] = (esp_partition_info_t) { .magic = ESP_PARTITION_MAGIC, .type = 0x55, .subtype = 0x66, .pos = { 0x200000, 0x1000 }, .label = "a", .flags = 3 };
    memcpy(e[0].label, "a\0bcdefghijklmno", 16);
    e[1] = (esp_partition_info_t) { .magic = ESP_PARTITION_MAGIC, .type = 1, .subtype = 2, .pos = { 0x201000, 0x1000 }, .flags = 1 };
    memcpy(e[1].label, "ABCDEFGHIJKLMNOP", 16);
    sign(2);
    TEST_ASSERT_EQUAL(2, count(ANY_T, ANY_S, NULL));
    const esp_partition_t *p = named("a");
    const char zeros[15] = { 0 };
    TEST_ASSERT_EQUAL_HEX8_ARRAY(zeros, p->label + 2, 15);
    TEST_ASSERT_TRUE(p->readonly && !p->encrypted);
    TEST_ASSERT_EQUAL_HEX(0x66, p->subtype);
    TEST_ASSERT_EQUAL_HEX(0x201000, named("ABCDEFGHIJKLMNOP")->address);
    // no memory for the list, which C takes for a table without a digest
    esp_partition_unload_all();
    void *held = NULL, **block;
    for (size_t size = 65536; size >= 16;) {
        block = heap_caps_malloc(size, MALLOC_CAP_8BIT);
        if (block) { *block = held; held = block; } else size /= 2;
    }
    const esp_partition_t *none = esp_partition_find_first(ANY_T, ANY_S, NULL);
    while (held) { block = held; held = *block; free(block); }
    TEST_ASSERT_NULL(none);
    TEST_ASSERT_EQUAL(2, count(ANY_T, ANY_S, NULL));
    // registered ones go with the rest
    TEST_ASSERT_EQUAL(ESP_OK, esp_partition_register_external(NULL, 0x210000, 0x1000, "x", 0x40, 1, &out));
    esp_partition_unload_all();
    f_table = NULL;
    TEST_ASSERT_EQUAL(9, count(ANY_T, ANY_S, NULL));
    restart();
}
TEST_CASE_MULTIPLE_STAGES("partition: a table that is damaged, missing or too much for the heap", "[partition][reset=SW_CPU_RESET]", bad_table, restarted);
#endif
