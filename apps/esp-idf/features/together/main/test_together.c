/* Unity cases for two link options on one Blood definition. Blood's side is ../blood/together.blood. */
#include <stdarg.h>
#include "esp_attr.h"
#include "esp_memory_utils.h"
#include "esp_private/cache_utils.h"
#include "unity.h"
#include "unity_test_runner.h"

extern const uint32_t tg_table[3];
uint32_t tg_def_pick(uint32_t i), tg_win_pick(uint32_t i), tg_calls_pick(uint32_t i);
uint32_t tg_def_vsum(uint32_t n, va_list args), tg_win_vsum(uint32_t n, va_list args);
uint32_t tg_sums(uint32_t n, ...), tg_iram_xor(...);

/* C's own definitions of two of Blood's weak ones. */
uint32_t IRAM_ATTR tg_win_pick(uint32_t i) { return i + 1000; }
uint32_t tg_win_vsum(uint32_t n, va_list args)
{
    uint32_t last = 0;
    while (n--) {
        last = va_arg(args, uint32_t);
    }
    return last;
}

TEST_CASE("a constant with a section is in RAM, whole", "[together]")
{
    TEST_ASSERT(esp_ptr_in_dram(tg_table));
    TEST_ASSERT_EQUAL_HEX32(0x11112222, tg_table[0]);
    TEST_ASSERT_EQUAL(77, tg_table[1]);
    TEST_ASSERT_EQUAL_PTR(tg_def_pick, (void *)tg_table[2]);
}

/* On the chip, a read of flash in here is a cache error and a panic. QEMU lets it pass. */
static uint32_t IRAM_ATTR without_cache(void)
{
    spi_flash_disable_interrupts_caches_and_other_cpu();
    uint32_t r = tg_def_pick(1) + tg_win_pick(1) + tg_iram_xor(0xF0u, 0x0Fu, 0x100000100ULL);
    spi_flash_enable_interrupts_caches_and_other_cpu();
    return r;
}

TEST_CASE("weak and variadic functions placed in IRAM run with the flash cache off", "[together]")
{
    TEST_ASSERT(esp_ptr_in_iram(tg_def_pick));
    TEST_ASSERT(esp_ptr_in_iram(tg_iram_xor));
    TEST_ASSERT_EQUAL(77 + 1001 + 0x1FF, without_cache());
}

TEST_CASE("Blood's calls of a placed weak function reach the definition that won", "[together]")
{
    TEST_ASSERT_EQUAL_HEX32(0x11112222 ^ 1000, tg_calls_pick(0));
    TEST_ASSERT_EQUAL_HEX32(77 ^ 1001, tg_calls_pick(1));
}

static uint32_t pass(uint32_t (*f)(uint32_t, va_list), uint32_t n, ...)
{
    va_list args;
    va_start(args, n);
    uint32_t r = f(n, args);
    va_end(args);
    return r;
}

TEST_CASE("a weak function takes a va_list from C, and one that Blood made from ...", "[together]")
{
    TEST_ASSERT_EQUAL(10, pass(tg_def_vsum, 4, 1, 2, 3, 4));
    TEST_ASSERT_EQUAL(4, pass(tg_win_vsum, 4, 1, 2, 3, 4));
    TEST_ASSERT_EQUAL(36 * 1000 + 8, tg_sums(8, 1, 2, 3, 4, 5, 6, 7, 8));
}

void app_main(void)
{
    unity_run_menu();
}
