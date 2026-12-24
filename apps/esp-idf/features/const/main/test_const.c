/* Unity cases for `const: true` on Blood's @c_static. Blood's side is ../blood/constants.blood and
 * ../moved/moved.blood. */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "esp_memory_utils.h"
#include "unity.h"
#include "unity_test_runner.h"

typedef struct {
    uint8_t tag;
    int8_t bias;
    int16_t step;
    uint16_t limit;
    bool on;
    const char *name;
    int32_t low;
    uint64_t wide;
    void (*hook)(void);
} row_t;

extern const uint32_t const_words[4], const_zeros[3], const_replaced[2], moved_words[3];
extern const void *const const_addresses[4], *const moved_addresses[2];
extern const char const_name[];
extern const row_t const_rows[2];
extern uint32_t const_not_const[2];
extern int const_c_data;
void const_c_hook(void);
uint32_t const_sum(void), const_first_word(void), const_first_replaced(void), const_pick_replaced(uint32_t i), const_bump(void), moved_sum(void);

/* The same rows, compiled by gcc. */
static const row_t s_rows[2] = {
    { .tag = 7, .bias = -3, .step = -300, .limit = 60000, .on = true, .name = const_name, .low = -5, .wide = 0x1122334455667788, .hook = const_c_hook },
    { .tag = 255, .bias = -128, .step = 32767, .limit = 65535, .on = false, .name = NULL, .low = INT32_MIN, .wide = 0xFFFFFFFFFFFFFFFE, .hook = NULL },
};
static const uint32_t s_words[4] = { 1, 0x80000000, 3000000000, 0xFFFFFFFF };

TEST_CASE("constants are in flash and hold their words", "[const]")
{
    const void *in_flash[] = { const_words, const_zeros, const_addresses, const_name, const_rows, s_words };
    for (int i = 0; i < sizeof(in_flash) / sizeof(in_flash[0]); i++) {
        printf("%p\n", in_flash[i]);
        TEST_ASSERT(esp_ptr_in_drom(in_flash[i]));
    }
    TEST_ASSERT_EQUAL_HEX32_ARRAY(s_words, const_words, 4);
    TEST_ASSERT_EACH_EQUAL_HEX32(0, const_zeros, 3);
    TEST_ASSERT_EQUAL_STRING("const name", const_name);
}

TEST_CASE("a constant holds the addresses of C's and Blood's functions and data", "[const]")
{
    TEST_ASSERT_EQUAL_PTR(const_c_hook, const_addresses[0]);
    TEST_ASSERT_EQUAL_PTR(const_words, const_addresses[1]);
    TEST_ASSERT_EQUAL_PTR(&const_c_data, const_addresses[2]);
    TEST_ASSERT_EQUAL_PTR(const_sum, const_addresses[3]);
    TEST_ASSERT_EQUAL(const_sum(), ((uint32_t (*)(void))const_addresses[3])());
}

TEST_CASE("a struct with 8- and 16-bit and signed fields equals gcc's byte for byte", "[const]")
{
    TEST_ASSERT_EQUAL_HEX8_ARRAY(s_rows, const_rows, sizeof(s_rows));
    TEST_ASSERT_EQUAL(-3, const_rows[0].bias);
    TEST_ASSERT_EQUAL(-300, const_rows[0].step);
    TEST_ASSERT_EQUAL(60000, const_rows[0].limit);
    int before = const_c_data;
    const_rows[0].hook();
    TEST_ASSERT_EQUAL(before + 1, const_c_data);
}

TEST_CASE("Blood reads its constant, and C's own definition when there is one", "[const]")
{
    TEST_ASSERT_EQUAL_UINT32(1, const_first_word());
    TEST_ASSERT_EQUAL_UINT32(1u + 0x80000000u + 3000000000u + 0xFFFFFFFFu, const_sum());
    TEST_ASSERT_EQUAL_UINT32(100, const_replaced[0]);
    TEST_ASSERT_EQUAL_UINT32(100, const_first_replaced());
    TEST_ASSERT_EQUAL(4, (uint32_t)const_replaced % 8);
    TEST_ASSERT_EQUAL_UINT32(100, const_pick_replaced(0));
    TEST_ASSERT_EQUAL_UINT32(200, const_pick_replaced(1));
}

TEST_CASE("a static without const stays writable, in RAM", "[const]")
{
    TEST_ASSERT(esp_ptr_in_dram(const_not_const));
    uint32_t before = const_not_const[0];
    TEST_ASSERT_EQUAL_UINT32(before + 1, const_bump());
    const_not_const[0] = 40;
    TEST_ASSERT_EQUAL_UINT32(41, const_bump());
}

TEST_CASE("a linker fragment moves a whole file's constants to RAM", "[const]")
{
    TEST_ASSERT(esp_ptr_in_dram(moved_words) && esp_ptr_in_dram(moved_addresses) && esp_ptr_in_iram(moved_sum));
    TEST_ASSERT_EQUAL_PTR(moved_words, moved_addresses[0]);
    TEST_ASSERT_EQUAL_PTR(const_words, moved_addresses[1]);
    TEST_ASSERT_EQUAL_UINT32(66, moved_sum());
}

static void overwrite(const uint32_t *at)
{
    uint32_t was = at[0];
    *(volatile uint32_t *)at = was + 1;
    printf("no fault: %s\n", *(const volatile uint32_t *)at == was ? "the write was lost" : "the write went through");
}
TEST_CASE("write: gcc's constant", "[write]") { overwrite(s_words); }
TEST_CASE("write: Blood's constant", "[write]") { overwrite(const_words); }

void app_main(void) { unity_run_menu(); }
