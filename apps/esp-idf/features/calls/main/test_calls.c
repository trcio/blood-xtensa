/* Unity cases for Blood's calls between instruction RAM, flash near it, and flash beyond a gap that no call8 spans.
   Blood's side is ../near/near.blood and ../far/far.blood. */
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include "esp_attr.h"
#include "esp_memory_utils.h"
#include "unity.h"
#include "unity_test_runner.h"

uint32_t calls_ram(uint32_t x);
uint32_t calls_near(uint32_t x);
uint32_t calls_far(uint32_t x);
uint32_t calls_ram_chain(uint32_t x);
uint32_t calls_far_chain(uint32_t x);
uint32_t calls_address(void);
/* gcc's twins of the first three: the same calls from the same places. */
uint32_t calls_gcc_ram(uint32_t x);
uint32_t calls_gcc_near(uint32_t x);
uint32_t calls_gcc_far(uint32_t x);
uint32_t calls_c_ram(uint32_t x);
uint32_t calls_c_near(uint32_t x);
uint32_t calls_c_far(uint32_t x);
void calls_note(uint32_t who, void *back);
extern char calls_gap[];

enum { RAM, NEAR, FAR };
static enum { NONE, SHORT, LONG } s_form[3];

/* The byte at a code address: both buses take whole words only. */
static IRAM_ATTR uint8_t code_byte(uintptr_t at)
{
    return *(const volatile uint32_t *)(at & ~3u) >> (at & 3) * 8;
}

/* What the caller's caller called with: `call8` is `..100101` in its first byte, and `callx8 a8` is E0 08 00. */
IRAM_ATTR void calls_note(uint32_t who, void *back)
{
    uintptr_t at = (((uintptr_t)back & 0x3FFFFFFF) | 0x40000000) - 3;
    s_form[who] = (code_byte(at) & 0x3F) == 0x25 ? SHORT
                : code_byte(at) == 0xE0 && (code_byte(at + 1) & 0xF0) == 0 ? LONG : NONE;
}

IRAM_ATTR __attribute__((noinline)) uint32_t calls_c_ram(uint32_t x)
{
    calls_note(RAM, __builtin_return_address(0));
    return x * 3 + 1;
}

IRAM_ATTR __attribute__((noinline)) uint32_t calls_gcc_ram(uint32_t x)
{
    return calls_c_far(calls_c_near(calls_c_ram(x)));
}

static uint32_t distance(const void *a, const void *b)
{
    return (uint32_t)abs((int)((intptr_t)a - (intptr_t)b));
}

/* Each Blood function calls the three C ones in this order. */
static uint32_t want(uint32_t x)
{
    return ((x * 3 + 1) * 5 + 4) * 7 + 2;
}

#define REACH (512 * 1024)

TEST_CASE("the image has code out of a call8's reach", "[calls]")
{
    TEST_ASSERT(esp_ptr_in_iram(calls_ram) && esp_ptr_in_iram(calls_c_ram));
    TEST_ASSERT(distance(calls_ram, calls_near) < REACH && distance(calls_ram, calls_c_near) < REACH);
    TEST_ASSERT(distance(calls_ram, calls_far) > REACH && distance(calls_near, calls_far) > REACH);
    TEST_ASSERT(distance(calls_far, calls_c_far) < REACH);
    TEST_ASSERT(calls_far > (uint32_t (*)(uint32_t))calls_gap);
}

/* Runs `blood` and gcc's twin of it. Every call arrives, and has the form gcc's has there: the linker is as careful with
   both, and may leave a call long that would just reach. `out` is the callee no call8 from here can reach. */
static void arrives(uint32_t (*blood)(uint32_t), uint32_t (*gcc)(uint32_t), int beside, int out)
{
    int forms[2][3];
    uint32_t (*const from[2])(uint32_t) = { blood, gcc };
    for (int f = 0; f < 2; f++) {
        s_form[RAM] = s_form[NEAR] = s_form[FAR] = NONE;
        for (uint32_t x = 0; x < 100; x += 33) {
            TEST_ASSERT_EQUAL_UINT32(want(x), from[f](x));
        }
        for (int who = RAM; who <= FAR; who++) {
            forms[f][who] = s_form[who];
        }
    }
    TEST_ASSERT_EQUAL_INT_ARRAY(forms[1], forms[0], 3);
    TEST_ASSERT_EQUAL(SHORT, forms[0][beside]);
    TEST_ASSERT_EQUAL(LONG, forms[0][out]);
}

TEST_CASE("calls from instruction RAM: short beside it, long to far flash", "[calls]")
{
    arrives(calls_ram, calls_gcc_ram, RAM, FAR);
}

TEST_CASE("calls from near flash: short beside it and to instruction RAM, long over the gap", "[calls]")
{
    arrives(calls_near, calls_gcc_near, NEAR, FAR);
    TEST_ASSERT_EQUAL(SHORT, s_form[RAM]);
}

TEST_CASE("calls from far flash: short beside it, long to instruction RAM and back over the gap", "[calls]")
{
    arrives(calls_far, calls_gcc_far, FAR, RAM);
    TEST_ASSERT_EQUAL(LONG, s_form[NEAR]);
}

TEST_CASE("Blood's own calls arrive over the same distances", "[calls]")
{
    TEST_ASSERT_EQUAL_UINT32(want(want(want(9))), calls_ram_chain(9));
    TEST_ASSERT_EQUAL_UINT32(want(want(want(9))), calls_far_chain(9));
}

TEST_CASE("a function called and used as a value keeps its address", "[calls]")
{
    TEST_ASSERT_EQUAL_PTR(calls_c_far, (void *)calls_address());
    TEST_ASSERT_EQUAL(LONG, s_form[FAR]);
}

void app_main(void)
{
    unity_run_menu();
}
