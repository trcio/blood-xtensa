/* The chip, its host and the system's functions are made up here. Each call is noted down as a few letters, and any one of them can be
 * made to fail. A case runs an operation once for each call in it, that call failing, and compares the notes with those that gcc's build of
 * IDF's own esp_flash_api.c takes. They are too long to keep, so what is kept is their CRC-32; SHOW prints them.
 *
 * A range that wraps past the end of 32 bits is left out: the C takes it for one that fits, and goes on until something stops it. */
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "esp_flash.h"
#include "esp_flash_internal.h"
#include "esp_heap_caps.h"
#include "esp_rom_crc.h"
#include "esp_spi_flash_counters.h"
#include "memspi_host_driver.h"
#include "sdkconfig.h"
#include "spi_flash_chip_driver.h"
#include "unity.h"
#include "unity_test_runner.h"

/* Not in any header that isn't the driver's own. */
extern const spi_flash_chip_t **esp_flash_registered_chips;
esp_err_t esp_flash_init_main(esp_flash_t *chip);
esp_err_t esp_flash_read_chip_id(esp_flash_t *chip, uint32_t *flash_id);
esp_err_t esp_flash_get_io_mode(esp_flash_t *chip, bool *qe);
esp_err_t esp_flash_set_io_mode(esp_flash_t *chip, bool qe);
esp_err_t esp_flash_suspend_cmd_init(esp_flash_t *chip);

#pragma GCC diagnostic ignored "-Wdeprecated-declarations" // the old names are exports too

#define SHOW 0
#define SIZE 0x40000
#define BAD 0x7001 // what a failing call answers

static char s_notes[8192];
static int s_at, s_calls, s_fail;
static uint32_t s_crc;
static uint8_t s_flash[0x2000]; // what is "in" the chip, from 0x3f0000 & 0x1fff on
static uint64_t s_protected;
static uint32_t s_id = 0x12345, s_caps, s_new_bits;
static bool s_direct, s_id_changes;

static bool note(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    s_at += vsnprintf(s_notes + s_at, sizeof(s_notes) - s_at, format, args);
    va_end(args);
    TEST_ASSERT_LESS_THAN(sizeof(s_notes) - 64, s_at);
    s_calls++;
    return s_calls == s_fail;
}
#define ANSWER(...) return note(__VA_ARGS__) ? BAD : ESP_OK

static esp_err_t os_start(void *arg) { TEST_ASSERT_EQUAL_PTR(&s_id, arg); ANSWER("S "); }
static esp_err_t os_end(void *arg) { TEST_ASSERT_EQUAL_PTR(&s_id, arg); ANSWER("E "); }
static esp_err_t os_protected(void *arg, size_t at, size_t size) { return note("p%x,%x ", at, size) ? s_new_bits ? ESP_ERR_NOT_ALLOWED : BAD : ESP_OK; }
static void *os_get(void *arg, size_t wanted, size_t *got)
{
    if (note("g%x ", wanted)) { *got = 0; return NULL; }
    *got = wanted > 3000 ? 3000 : wanted; // less than was asked for
    return heap_caps_malloc(*got, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
}
static void os_release(void *arg, void *buffer) { note("l%d ", buffer != NULL); free(buffer); }
static const esp_flash_os_functions_t s_os = {
    .start = os_start, .end = os_end, .region_protected = os_protected, .get_temp_buffer = os_get, .release_temp_buffer = os_release,
};

static esp_err_t host_config(spi_flash_host_inst_t *host) { note("c "); return ESP_OK; }
static esp_err_t host_read_id(spi_flash_host_inst_t *host, uint32_t *id) { *id = s_id; ANSWER("hi "); }
static bool host_direct_write(spi_flash_host_inst_t *host, const void *p) { note("dw "); return s_direct; }
static bool host_direct_read(spi_flash_host_inst_t *host, const void *p) { note("dr "); return s_direct; }
static esp_err_t host_flush(spi_flash_host_inst_t *host, uint32_t at, uint32_t size) { ANSWER("f%x,%x ", at, size); }
static const spi_flash_host_driver_t s_driver = {
    .dev_config = host_config, .read_id = host_read_id, .supports_direct_write = host_direct_write, .supports_direct_read = host_direct_read, .flush_cache = host_flush,
};
static memspi_host_inst_t s_host = { .inst.driver = &s_driver, .spi = (void *)4 };

static esp_err_t chip_probe(esp_flash_t *chip, uint32_t id) { ANSWER("pr%x ", id); }
static esp_err_t chip_other(esp_flash_t *chip, uint32_t id) { note("po "); return ESP_ERR_NOT_FOUND; }
static esp_err_t chip_size(esp_flash_t *chip, uint32_t *size) { *size = SIZE; ANSWER("sz "); }
static esp_err_t chip_erase_sector(esp_flash_t *chip, uint32_t at) { ANSWER("es%x ", at); }
static esp_err_t chip_erase_block(esp_flash_t *chip, uint32_t at) { ANSWER("eb%x ", at); }
static esp_err_t chip_get_wp(esp_flash_t *chip, bool *out) { *out = true; ANSWER("gw "); }
static esp_err_t chip_set_wp(esp_flash_t *chip, bool on) { ANSWER("sw%d ", on); }
static esp_err_t chip_get_protected(esp_flash_t *chip, uint64_t *out) { *out = s_protected; ANSWER("gp "); }
static esp_err_t chip_set_protected(esp_flash_t *chip, uint64_t bits) { s_protected = bits; ANSWER("sp%llx ", bits); }
static esp_err_t chip_read(esp_flash_t *chip, void *to, uint32_t at, uint32_t size)
{
    for (uint32_t i = 0; i < size; i++) ((uint8_t *)to)[i] = s_flash[(at + i) % sizeof(s_flash)];
    ANSWER("r%x,%x ", at, size);
}
static esp_err_t chip_write(esp_flash_t *chip, const void *from, uint32_t at, uint32_t size)
{
    for (uint32_t i = 0; i < size; i++) s_flash[(at + i) % sizeof(s_flash)] &= ((const uint8_t *)from)[i];
    ANSWER("w%x,%x:%08lx ", at, size, esp_rom_crc32_le(0, from, size));
}
static esp_err_t chip_write_encrypted(esp_flash_t *chip, const void *from, uint32_t at, uint32_t size) { ANSWER("we%x,%x:%08lx ", at, size, esp_rom_crc32_le(0, from, size)); }
static esp_err_t chip_set_mode(esp_flash_t *chip) { return note("m%d ", chip->read_mode) ? s_new_bits ? ESP_ERR_FLASH_NO_RESPONSE : BAD : ESP_OK; }
static esp_err_t chip_get_mode(esp_flash_t *chip, esp_flash_io_mode_t *mode) { *mode = SPI_FLASH_QOUT; ANSWER("gm "); }
static esp_err_t chip_read_id(esp_flash_t *chip, uint32_t *id) { *id = s_id; if (s_id_changes) s_id++; ANSWER("i "); }
static esp_err_t chip_yield(esp_flash_t *chip, uint32_t suspended) { ANSWER("y%lu ", suspended); }
static esp_err_t chip_suspend(esp_flash_t *chip) { ANSWER("ss "); }
static esp_err_t chip_unique(esp_flash_t *chip, uint64_t *id) { *id = 0x1122334455667788; ANSWER("u "); }
static spi_flash_caps_t chip_caps(esp_flash_t *chip) { note("cc "); return s_caps; }
static const esp_flash_region_t s_regions[] = { { 0x30000, 0x1000 }, { 0x3f000, 0x1000 } };
static const spi_flash_chip_t s_full = {
    .name = "made up", .probe = chip_probe, .detect_size = chip_size, .erase_sector = chip_erase_sector, .erase_block = chip_erase_block, .sector_size = 4096, .block_erase_size = 65536,
    .get_chip_write_protect = chip_get_wp, .set_chip_write_protect = chip_set_wp, .num_protectable_regions = 2, .protectable_regions = s_regions,
    .get_protected_regions = chip_get_protected, .set_protected_regions = chip_set_protected, .read = chip_read, .write = chip_write, .write_encrypted = chip_write_encrypted,
    .set_io_mode = chip_set_mode, .get_io_mode = chip_get_mode, .read_id = chip_read_id, .yield = chip_yield, .sus_setup = chip_suspend, .read_unique_id = chip_unique,
    .get_chip_caps = chip_caps,
};
static const spi_flash_chip_t s_empty = { .name = "does nothing", .probe = chip_other };

static esp_flash_t s_chip;
static void fresh(const spi_flash_chip_t *driver)
{
    s_chip = (esp_flash_t) { .host = &s_host.inst, .chip_drv = driver, .os_func = &s_os, .os_func_data = &s_id, .read_mode = SPI_FLASH_DIO, .size = SIZE };
    memset(s_flash, 0xff, sizeof(s_flash));
    s_id = 0x12345; s_caps = SPI_FLASH_CHIP_CAP_32MB_SUPPORT | SPI_FLASH_CHIP_CAP_UNIQUE_ID | SPI_FLASH_CHIP_CAP_SUSPEND; s_protected = 0; s_new_bits = 0; s_direct = false; s_id_changes = false;
}

static void take_notes(int fail) { s_at = s_calls = 0; s_fail = fail; s_notes[0] = 0; }
static void add_notes(const char *name, int fail, esp_err_t err)
{
    s_fail = 0;
    s_at += snprintf(s_notes + s_at, sizeof(s_notes) - s_at, "= %x", err);
#if SHOW
    printf("%s %d: %s\n", name, fail, s_notes);
#endif
    s_crc = esp_rom_crc32_le(s_crc, (const uint8_t *)s_notes, s_at);
}
/* Runs the code, which sets `answer`, with nothing failing and then with each call failing in turn. */
#define RUN(name, code) do { \
        for (int fail_ = 0, calls_ = 0; fail_ <= calls_; fail_++) { \
            esp_err_t answer = -2; \
            take_notes(fail_); \
            code \
            if (fail_ == 0) calls_ = s_calls; \
            add_notes(name, fail_, answer); \
        } \
    } while (0)
#define EACH(call) RUN(#call, answer = call;)
static void expect(uint32_t crc)
{
    printf("notes: 0x%08lx\n", s_crc);
    TEST_ASSERT_EQUAL_HEX32(crc, s_crc);
}
#ifdef CONFIG_SPI_FLASH_VERIFY_WRITE
#define EITHER(plain, verified) expect(verified)
#else
#define EITHER(plain, verified) expect(plain)
#endif
void setUp(void) { s_crc = 0; s_fail = 0; fresh(&s_full); }
void tearDown(void) { s_fail = 0; }

static const uint32_t s_in_flash[20] = { 0x03020100, 0x07060504, 0x0b0a0908, 0x0f0e0d0c, 0x13121110, 0x17161514, 0x1b1a1918, 0x1f1e1d1c, 0x23222120, 0x27262524, 0x2b2a2928, 0x2f2e2d2c, 1, 2, 3, 4, 5, 6, 7, 8 };
static uint8_t s_in_ram[20000] __attribute__((aligned(4)));

TEST_CASE("flash: a chip nobody set up, and one that can do nothing", "[flash]")
{
    uint32_t n; uint64_t wide; bool b; const esp_flash_region_t *regions;
    for (int kind = 0; kind < 2; kind++) {
        fresh(kind ? &s_empty : NULL);
        EACH(esp_flash_read(&s_chip, &n, 0, 4)); EACH(esp_flash_write(&s_chip, &n, 0, 4)); EACH(esp_flash_write_encrypted(&s_chip, 0, &n, 16));
        EACH(esp_flash_erase_region(&s_chip, 0, 4096)); EACH(esp_flash_erase_chip(&s_chip)); EACH(esp_flash_get_physical_size(&s_chip, &n));
        EACH(esp_flash_get_chip_write_protect(&s_chip, &b)); EACH(esp_flash_set_chip_write_protect(&s_chip, true));
        EACH(esp_flash_get_protectable_regions(&s_chip, &regions, &n)); EACH(esp_flash_get_protected_region(&s_chip, s_regions, &b)); EACH(esp_flash_set_protected_region(&s_chip, s_regions, true));
        EACH(esp_flash_read_id(&s_chip, &n)); EACH(esp_flash_read_id(&s_chip, NULL)); EACH(esp_flash_get_io_mode(&s_chip, &b)); EACH(esp_flash_set_io_mode(&s_chip, true));
        if (kind == 0) EACH(esp_flash_read_unique_chip_id(&s_chip, &wide));
        TEST_ASSERT_EQUAL(kind, esp_flash_chip_driver_initialized(&s_chip));
    }
    expect(0xfa408e13);
}

TEST_CASE("flash: setting a chip up", "[flash]")
{
    const spi_flash_chip_t *drivers[] = { &s_empty, &s_full, NULL }, **registered = esp_flash_registered_chips;
    RUN("init", fresh(&s_full); s_chip.size = 0; esp_err_t e = esp_flash_init(&s_chip); note("%lx %lx", s_chip.size, s_chip.chip_id); answer = e;);
    RUN("init main", fresh(&s_full); esp_err_t e = esp_flash_init_main(&s_chip); note("%lx %lx", s_chip.size, s_chip.chip_id); answer = e;);
    RUN("octal", fresh(&s_full); s_chip.read_mode = SPI_FLASH_OPI_STR; answer = esp_flash_init_main(&s_chip););
    RUN("octal, not main", fresh(&s_full); s_chip.read_mode = SPI_FLASH_OPI_DTR; answer = esp_flash_init(&s_chip););
    RUN("no answer, dio", fresh(&s_full); s_new_bits = 1; answer = esp_flash_init(&s_chip););
    RUN("no answer, qio", fresh(&s_full); s_new_bits = 1; s_chip.read_mode = SPI_FLASH_QIO; answer = esp_flash_init(&s_chip););
    RUN("no caps", fresh(&s_full); s_caps = 0; answer = esp_flash_init(&s_chip););
    RUN("an id that changes", fresh(&s_full); s_id_changes = true; answer = esp_flash_init(&s_chip););
    esp_flash_registered_chips = drivers;
    RUN("detect", fresh(NULL); esp_err_t e = esp_flash_init(&s_chip); note("%d", s_chip.chip_drv == &s_full); answer = e;);
    RUN("detect main", fresh(NULL); answer = esp_flash_init_main(&s_chip););
    drivers[1] = NULL;
    RUN("detect nothing", fresh(NULL); answer = esp_flash_init(&s_chip););
    esp_flash_registered_chips = registered;
    RUN("null", answer = esp_flash_init(NULL););
    RUN("no host", fresh(&s_full); s_chip.host = NULL; answer = esp_flash_init(&s_chip););
    RUN("no spi", fresh(&s_full); s_host.spi = NULL; esp_err_t e = esp_flash_init_main(&s_chip); s_host.spi = (void *)4; answer = e;);
    expect(0xb7d42e43);
}

TEST_CASE("flash: asking a chip", "[flash]")
{
    uint32_t n = 0; uint64_t wide = 0; bool b = false; const esp_flash_region_t *regions, wrong = { 1, 2 };
    EACH(esp_flash_read_id(&s_chip, &n)); TEST_ASSERT_EQUAL_HEX32(0x12345, n);
    EACH(esp_flash_read_chip_id(&s_chip, &n));
    EACH(esp_flash_read_unique_chip_id(&s_chip, &wide)); TEST_ASSERT_TRUE(wide == 0x1122334455667788);
    EACH(esp_flash_read_unique_chip_id(&s_chip, NULL));
    RUN("no unique id", fresh(&s_full); s_caps = 0; answer = esp_flash_read_unique_chip_id(&s_chip, &wide););
    EACH(esp_flash_get_physical_size(&s_chip, &n)); EACH(esp_flash_get_physical_size(&s_chip, NULL)); EACH(esp_flash_get_size(&s_chip, &n)); EACH(esp_flash_get_size(&s_chip, NULL));
    RUN("size", s_chip.size = 0; n = 0; esp_err_t e = esp_flash_get_size(&s_chip, &n); note("%lx %lx", n, s_chip.size); answer = e;);
    EACH(esp_flash_get_chip_write_protect(&s_chip, &b)); EACH(esp_flash_get_chip_write_protect(&s_chip, NULL)); EACH(esp_flash_set_chip_write_protect(&s_chip, true)); EACH(esp_flash_set_chip_write_protect(&s_chip, false));
    EACH(esp_flash_get_protectable_regions(&s_chip, &regions, &n)); TEST_ASSERT_EQUAL(2, n); TEST_ASSERT_EQUAL_PTR(s_regions, regions);
    EACH(esp_flash_get_protectable_regions(&s_chip, NULL, &n)); TEST_ASSERT_EQUAL(0, n); EACH(esp_flash_get_protectable_regions(&s_chip, &regions, NULL));
    for (int i = 0; i < 2; i++) for (int bits = 0; bits < 4; bits++) {
        RUN("get region", s_protected = bits; b = false; esp_err_t e = esp_flash_get_protected_region(&s_chip, &s_regions[i], &b); note("%d", b); answer = e;);
        RUN("protect", s_protected = bits; answer = esp_flash_set_protected_region(&s_chip, &s_regions[i], true););
        RUN("unprotect", s_protected = bits; answer = esp_flash_set_protected_region(&s_chip, &s_regions[i], false););
    }
    EACH(esp_flash_get_protected_region(&s_chip, &wrong, &b)); EACH(esp_flash_get_protected_region(&s_chip, NULL, &b)); EACH(esp_flash_get_protected_region(&s_chip, s_regions, NULL));
    EACH(esp_flash_set_protected_region(&s_chip, &wrong, true)); EACH(esp_flash_set_protected_region(&s_chip, NULL, true));
    RUN("get mode", b = false; esp_err_t e = esp_flash_get_io_mode(&s_chip, &b); note("%d", b); answer = e;);
    EACH(esp_flash_set_io_mode(&s_chip, true)); EACH(esp_flash_set_io_mode(&s_chip, false));
    EACH(esp_flash_suspend_cmd_init(&s_chip));
    RUN("no suspend", fresh(&s_full); s_caps = 0; answer = esp_flash_suspend_cmd_init(&s_chip););
    expect(0xa2ca1377);
}

TEST_CASE("flash: erasing", "[flash]")
{
    static const struct { uint32_t at, size; } ranges[] = {
        { 0, 0 }, { 0, 0x1000 }, { 0x1000, 0x3000 }, { 0xf000, 0x12000 }, { 0, 0x10000 }, { 0x10000, 0x21000 }, { 0x3f000, 0x1000 }, { 0x3f000, 0x2000 }, { 0x41000, 0 }, { 0x100, 0x1000 }, { 0x1000, 0x100 },
    };
#ifndef CONFIG_SPI_FLASH_DANGEROUS_WRITE_FAILS // else a refusal other than ESP_ERR_NOT_ALLOWED aborts
    s_new_bits = 1;
#endif
    for (int bits = 0; bits < 4; bits += 3) for (int i = 0; i < 11; i++) {
        s_protected = bits;
        char name[40];
        snprintf(name, sizeof(name), "erase %lx,%lx", ranges[i].at, ranges[i].size);
        RUN(name, answer = esp_flash_erase_region(&s_chip, ranges[i].at, ranges[i].size););
    }
    s_protected = 0;
    EACH(esp_flash_erase_chip(&s_chip));
    spi_flash_chip_t odd = s_full;
    s_chip.chip_drv = &odd;
    odd.block_erase_size = 0; EACH(esp_flash_erase_region(&s_chip, 0, 0x11000));
    odd.block_erase_size = 4096; EACH(esp_flash_erase_region(&s_chip, 0, 0x2000));
    odd.block_erase_size = 5000; EACH(esp_flash_erase_region(&s_chip, 0, 0x2000));
    odd.sector_size = 0; EACH(esp_flash_erase_region(&s_chip, 0, 0x2000));
    odd = s_full; odd.yield = NULL; odd.get_protected_regions = NULL; EACH(esp_flash_erase_region(&s_chip, 0, 0x2000));
    odd.erase_block = NULL; EACH(esp_flash_erase_region(&s_chip, 0, 0x2000));
    esp_flash_os_functions_t less = s_os;
    fresh(&s_full); s_chip.os_func = &less; less.region_protected = NULL; less.start = NULL; less.end = NULL;
    EACH(esp_flash_erase_region(&s_chip, 0, 0x2000));
    EITHER(0x2df2d9b7, 0x781b9911);
}

TEST_CASE("flash: reading", "[flash]")
{
    static const uint32_t sizes[] = { 0, 1, 7, 64, 4096, 16384, 16385, 20000 };
    for (int i = 0; i < sizeof(s_flash); i++) s_flash[i] = i * 7;
    for (int i = 0; i < 8; i++) RUN("to ram", memset(s_in_ram, 0, sizeof(s_in_ram)); esp_err_t e = esp_flash_read(&s_chip, s_in_ram, 0x123, sizes[i]); note("%08lx", esp_rom_crc32_le(0, s_in_ram, 20000)); answer = e;);
    // Not a place the driver takes for internal data memory. It wants whole words, and gcc would make a memset of bytes out of a loop.
    volatile uint32_t *other = heap_caps_malloc(8192, MALLOC_CAP_EXEC);
    TEST_ASSERT_NOT_NULL(other);
    for (int i = 3; i < 5; i++) {
        RUN("elsewhere", for (int k = 0; k < 2048; k++) other[k] = 0; esp_err_t e = esp_flash_read(&s_chip, (void *)other, 0x124, sizes[i]); uint32_t sum = 0; for (int k = 0; k < 2048; k++) sum = sum * 31 + other[k]; note("%08lx", sum); answer = e;);
    }
    esp_flash_os_functions_t less = s_os;
    s_direct = false; s_chip.os_func = &less; less.get_temp_buffer = NULL; less.release_temp_buffer = NULL;
    EACH(esp_flash_read(&s_chip, (void *)other, 0, 64)); EACH(esp_flash_read(&s_chip, s_in_ram, 0, 64));
    heap_caps_free((void *)other);
    EACH(esp_flash_read(&s_chip, NULL, 0, 4)); EACH(esp_flash_read(&s_chip, s_in_ram, SIZE, 1)); EACH(esp_flash_read(&s_chip, s_in_ram, SIZE + 1, 0));
    EACH(esp_flash_read(&s_chip, s_in_ram, SIZE, 0));
    expect(0xd7445033);
}

TEST_CASE("flash: writing", "[flash]")
{
    static const uint32_t sizes[] = { 0, 1, 7, 64, 100, 8192, 8196, 20000 };
#ifndef CONFIG_SPI_FLASH_DANGEROUS_WRITE_FAILS
    s_new_bits = 1;
#endif
    for (int i = 0; i < sizeof(s_in_ram); i++) s_in_ram[i] = i * 5 + (i >> 8);
#define WIPE memset(s_flash, 0xff, sizeof(s_flash))
    for (int i = 0; i < 7; i++) RUN("from ram", WIPE; esp_err_t e = esp_flash_write(&s_chip, s_in_ram, 0x123, sizes[i]); note("%08lx", esp_rom_crc32_le(0, s_flash, sizeof(s_flash))); answer = e;);
    for (int direct = 0; direct < 2; direct++) for (int size = 1; size <= 80; size += size < 30 ? 13 : 16) RUN("from flash", WIPE; s_direct = direct; answer = esp_flash_write(&s_chip, s_in_flash, 0x120, size););
    s_direct = false;
    EACH(esp_flash_write(&s_chip, NULL, 0, 4)); EACH(esp_flash_write(&s_chip, s_in_ram, SIZE, 1)); EACH(esp_flash_write(&s_chip, s_in_ram, SIZE + 1, 0));
    // bits that are zero stay so: the options for it say something, and a check afterwards fails
    RUN("over", WIPE; memset(s_flash, 0, 32); answer = esp_flash_write(&s_chip, s_in_ram, 0, 100););
    RUN("over, from flash", WIPE; memset(s_flash + 40, 0, 4); answer = esp_flash_write(&s_chip, s_in_flash, 0, 80););
    EITHER(0x7d8f097c, 0x78d7efd5);
}

/* The only flash with encryption is the main one, so the chip that isn't there takes its place. The addresses are those of flash that is erased,
 * since what is read back around a write comes through the cache. */
TEST_CASE("flash: writing encrypted flash", "[flash]")
{
    esp_flash_t *main = esp_flash_default_chip;
    esp_flash_erase_region(main, 0x3f0000, 0x1000);
    const uint32_t at = 0x3f0000;
#ifndef CONFIG_SPI_FLASH_DANGEROUS_WRITE_FAILS
    s_new_bits = 1;
#endif
    for (int i = 0; i < 256; i++) s_in_ram[i] = i * 3;
    RUN("not the main flash", answer = esp_flash_write_encrypted(&s_chip, at, s_in_ram, 32););
    s_chip.size = 0x400000;
    esp_flash_default_chip = &s_chip;
    for (int from = 0; from <= 48; from += 16) for (int size = 0; size <= 80; size += 16) {
        RUN("from ram", answer = esp_flash_write_encrypted(NULL, at + from, s_in_ram, size););
        RUN("from flash", answer = esp_flash_write_encrypted(NULL, at + from, s_in_flash, size););
    }
    EACH(esp_flash_write_encrypted(NULL, at + 8, s_in_ram, 16)); EACH(esp_flash_write_encrypted(NULL, at, s_in_ram, 24)); EACH(esp_flash_write_encrypted(NULL, at, NULL, 16)); EACH(esp_flash_write_encrypted(NULL, 0x400000, s_in_ram, 16));
    EACH(esp_flash_read_encrypted(NULL, 0x3ffff0, s_in_ram, 32)); EACH(esp_flash_read_encrypted(NULL, at, NULL, 32)); EACH(esp_flash_read_encrypted(NULL, at, NULL, 0));
    esp_flash_default_chip = main;
    TEST_ASSERT_EQUAL(ESP_OK, esp_flash_read_encrypted(NULL, at + 0x10, s_in_ram, 5));
    TEST_ASSERT_EQUAL_HEX8(0xff, s_in_ram[4]);
    EITHER(0x07d4cda0, 0x3ba9925f);
}

#ifdef CONFIG_SPI_FLASH_ENABLE_COUNTERS
TEST_CASE("flash: counting", "[flash]")
{
    esp_flash_reset_counters();
    const esp_flash_counters_t *c = esp_flash_get_counters();
    TEST_ASSERT_EQUAL_PTR(c, spi_flash_get_counters());
    esp_flash_read(&s_chip, s_in_ram, 0, 20000);
    memset(s_in_ram, 0xff, sizeof(s_in_ram));
    esp_flash_write(&s_chip, s_in_ram, 0, 8196);
    esp_flash_write(&s_chip, s_in_flash, 0, 0);
    esp_flash_erase_region(&s_chip, 0, 0x11000);
    TEST_ASSERT_EQUAL(1, c->read.count); TEST_ASSERT_EQUAL(20000, c->read.bytes);
    TEST_ASSERT_EQUAL(1, c->write.count); TEST_ASSERT_EQUAL(8196, c->write.bytes);
    TEST_ASSERT_EQUAL(1, c->erase.count); TEST_ASSERT_EQUAL(0x11000, c->erase.bytes);
    TEST_ASSERT_TRUE(c->read.time > 0 && c->erase.time > 0);
    esp_flash_dump_counters(NULL); esp_flash_dump_counters(stdout); spi_flash_dump_counters();
    spi_flash_reset_counters();
    TEST_ASSERT_EACH_EQUAL_UINT32(0, c, 9);
}
#endif

void app_main(void) { unity_run_menu(); }
