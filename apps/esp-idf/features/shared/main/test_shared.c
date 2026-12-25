/* Unity cases for exports that C and Blood both call. Blood's side is ../blood/shared.blood. */
#include <stdbool.h>
#include <stdint.h>
#include "esp_attr.h"
#include "esp_memory_utils.h"
#include "unity.h"
#include "unity_test_runner.h"

typedef struct { uint32_t a, b, c, d, e; } words_t;

uint64_t sh_mix(uint64_t a, float b, uint32_t c, double d, uint32_t e, uint32_t f, uint64_t g);
uint64_t sh_via_mix(uint64_t a, float b, uint32_t c, double d, uint32_t e, uint32_t f, uint64_t g);
double sh_half(double x);
double sh_via_half(double x);
uint32_t sh_sum(const words_t *w);
uint32_t sh_via_sum(uint32_t x);
void sh_fill(words_t *w, uint32_t x);
uint32_t sh_via_fill(uint32_t x);
bool sh_odd(uint32_t x);
uint32_t sh_via_odd(uint32_t x);
uint8_t sh_low(uint32_t x);
uint32_t sh_via_low(uint32_t x);
void sh_nothing(uint32_t x);
bool sh_same_nothing(uint32_t x);
uint32_t sh_pick(bool on, uint32_t x);
uint32_t sh_via_pick(uint32_t x);
uint32_t sh_ram(uint32_t x);
uint32_t sh_via_ram(uint32_t x);
uint32_t sh_left_out(uint32_t x);
uint32_t sh_via_left_out(uint32_t x);

void sh_here(void);
static uintptr_t s_from;

/* The windowed ABI keeps the call's size in the top two bits of a return address: these are the caller's. */
IRAM_ATTR __attribute__((noinline)) void sh_here(void)
{
    s_from = ((uintptr_t)__builtin_return_address(0) & 0x3FFFFFFF) | 0x40000000;
}

/* Runs both calls and says whether the same function answered: `sh_here` came back to one place. */
#define SAME_FUNCTION(c_call, blood_call) ({ \
    s_from = 0; c_call; uintptr_t c = s_from; \
    s_from = 0; blood_call; uintptr_t b = s_from; \
    TEST_ASSERT_NOT_EQUAL(0, c); TEST_ASSERT_NOT_EQUAL(0, b); c == b; })

TEST_CASE("C and Blood run one function, with every argument where it looks", "[shared]")
{
    uint64_t from_c = 0, from_blood = 0;
    TEST_ASSERT(SAME_FUNCTION(from_c = sh_mix(5000000007ULL, 3.0f, 4, 5.0, 6, 7, 0xAAAA0000BBBBULL),
                              from_blood = sh_via_mix(5000000007ULL, 3.0f, 4, 5.0, 6, 7, 0xAAAA0000BBBBULL)));
    uint64_t want = (5000000007ULL + 3 + 400 + 50000 + 6000000 + 700000000ULL) ^ 0xAAAA0000BBBBULL;
    /* Unity is built without its 64-bit comparisons. */
    TEST_ASSERT(from_c == want && from_blood == want);
    double half_c = 0, half_blood = 0;
    TEST_ASSERT(SAME_FUNCTION(half_c = sh_half(5.0), half_blood = sh_via_half(5.0)));
    TEST_ASSERT(half_c == 2.5 && half_blood == 2.5);
}

TEST_CASE("a struct behind a pointer, read and written", "[shared]")
{
    words_t w = { 1, 2, 3, 4, 5 };
    uint32_t from_c = 0, from_blood = 0;
    TEST_ASSERT(SAME_FUNCTION(from_c = sh_sum(&w), from_blood = sh_via_sum(1)));
    TEST_ASSERT_EQUAL(54321, from_c);
    TEST_ASSERT_EQUAL(54321, from_blood);
    TEST_ASSERT(SAME_FUNCTION(sh_fill(&w, 9), from_blood = sh_via_fill(9)));
    TEST_ASSERT_EQUAL(9, w.a);
    TEST_ASSERT_EQUAL(2, w.b);
    TEST_ASSERT_EQUAL(45, w.e);
    TEST_ASSERT_EQUAL(945, from_blood);
}

TEST_CASE("results narrower than a register, and none", "[shared]")
{
    for (uint32_t x = 0x1FE; x < 0x203; x++) {
        TEST_ASSERT(SAME_FUNCTION(TEST_ASSERT_EQUAL(x & 1, sh_odd(x)), TEST_ASSERT_EQUAL(x & 1, sh_via_odd(x))));
        TEST_ASSERT(SAME_FUNCTION(TEST_ASSERT_EQUAL((uint8_t)x, sh_low(x)), TEST_ASSERT_EQUAL((uint8_t)x, sh_via_low(x))));
    }
    TEST_ASSERT(SAME_FUNCTION(sh_nothing(1), TEST_ASSERT(sh_same_nothing(1))));
    TEST_ASSERT(sh_same_nothing(0));
}

TEST_CASE("a bool argument keeps two functions, which agree", "[shared]")
{
    for (uint32_t x = 8; x < 12; x++) {
        uint32_t want = x > 9 ? x : x + 7;
        TEST_ASSERT(!SAME_FUNCTION(TEST_ASSERT_EQUAL(want, sh_pick(x > 9, x)), TEST_ASSERT_EQUAL(want, sh_via_pick(x))));
    }
}

TEST_CASE("an export placed in instruction RAM is there for Blood's callers too", "[shared]")
{
    TEST_ASSERT(esp_ptr_in_iram(sh_ram));
    TEST_ASSERT(SAME_FUNCTION(TEST_ASSERT_EQUAL_HEX32(0x1234567B, sh_ram(3)), TEST_ASSERT_EQUAL_HEX32(0x1234567B, sh_via_ram(3))));
    TEST_ASSERT(esp_ptr_in_iram((void *)s_from));
}

TEST_CASE("an export that port.cmake leaves out is Blood's alone, beside C's function of that name", "[shared]")
{
    s_from = 0;
    TEST_ASSERT_EQUAL(1005, sh_left_out(5));
    TEST_ASSERT_EQUAL(0, s_from);
    TEST_ASSERT_EQUAL(6, sh_via_left_out(5));
    TEST_ASSERT_NOT_EQUAL(0, s_from);
}

void app_main(void)
{
    unity_run_menu();
}
