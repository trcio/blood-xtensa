/* Unity cases for `@export("name", weak: true)`, from C's side. Blood's callers are ../blood/weak.blood. */
#include <stdio.h>
#include "esp_private/cache_utils.h"
#include "esp_attr.h"
#include "unity.h"
#include "unity_test_runner.h"
#include "elsewhere.h"
#include "hooks.h"

void wk_call_narrow(int32_t *out, size_t n), wk_call_small(int32_t *out, size_t n), wk_call_wide(uint64_t *out, size_t n);
void wk_call_floats(double *out, size_t n), wk_call_outs(bool win, int64_t *out, size_t n);
uint32_t wk_call_color(void);
void wk_call_records(bool win, uint32_t *out, size_t n), wk_call_results(uint32_t *out, size_t n), wk_call_shape(uint32_t *out, size_t n);
void wk_call_slices(bool win, uint32_t *out, size_t n);
uint32_t wk_call_handles(bool win), wk_call_cell(bool win);
uint32_t wk_far_count(void), wk_far_rare(void), wk_far_fill(void), wk_far_stop(void), wk_far_byte(uint32_t x), wk_far_pad(uint32_t x);
void wk_call_sizes(int64_t *out, size_t n), wk_call_maybe(uint32_t *out, size_t n);
uint32_t wk_call_count(void), wk_call_rare(void), wk_call_fill(void), wk_call_stop(void), wk_call_sum(uint32_t n), wk_near(uint32_t x);
uint32_t wk_call_value(bool win, uint32_t x), wk_call_relay(uint32_t x), wk_call_callback(uint32_t x);
uint32_t wk_call_archive(void), wk_call_twins(void), wk_twin_calls(void), wk_call_iram(uint32_t x);

uint32_t wk_apply(uint32_t (*f)(uint32_t), uint32_t x) { return f(x); }
const uint32_t *wk_address_of(const uint32_t *x, size_t n) { return x; }
static uint32_t s_touched;
void wk_touched(uint32_t x) { s_touched += x; }

#define EQ(want, got) TEST_ASSERT_EQUAL_INT32((int32_t)(want), (int32_t)(got))
/* Unity is built without 64-bit support here. */
#define EQ64(want, got) TEST_ASSERT((uint64_t)(want) == (uint64_t)(got))

TEST_CASE("C calls the default where it defines nothing, and its own where it does", "[weak]")
{
    EQ(narrow(1, 200, -100, 60000, -30000, true, -1, 255, -2), wk_def_narrow(200, -100, 60000, -30000, true, -1, 255, -2));
    EQ(narrow(2, 200, -100, 60000, -30000, true, -1, 255, -2), wk_win_narrow(200, -100, 60000, -30000, true, -1, 255, -2));
    EQ64(wide(1, 1, 2, 3, 4, 5, 6), wk_def_wide(1, 2, 3, 4, 5, 6));
    EQ64(wide(2, 1, 2, 3, 4, 5, 6), wk_win_wide(1, 2, 3, 4, 5, 6));
    EQ(6, wk_def_big(5).words[8]);
    EQ(58, wk_win_big(5).words[8]);
}

TEST_CASE("Blood passes numbers, and takes them back", "[weak]")
{
    int32_t n[6];
    wk_call_narrow(n, 2);
    EQ(narrow(1, 200, -100, 60000, -30000, true, -1, 255, -2), n[0]);
    EQ(narrow(2, 200, -100, 60000, -30000, true, -1, 255, -2), n[1]);
    wk_call_small(n, 6);
    EQ(300 & 127, n[0]); EQ(200, n[1]); EQ(-1500, n[2]); EQ(-6000, n[3]); EQ(1, n[4]); EQ(0, n[5]);
    uint64_t w[2];
    wk_call_wide(w, 2);
    EQ64(wide(1, 7, 0x123456789ABCDEF0, -3, 1e10, -5000000000LL, 9), w[0]);
    EQ64(wide(2, 7, 0x123456789ABCDEF0, -3, 1e10, -5000000000LL, 9), w[1]);
    double f[6];
    wk_call_floats(f, 6);
    TEST_ASSERT(f[0] == 2.5 && f[1] == 12 && f[2] == 3.25 && f[3] == 18 && f[4] == 5 && f[5] == 32);
    int64_t s[2];
    wk_call_sizes(s, 2);
    EQ(-1000, s[0]); EQ(1000, s[1]);
    EQ(GREEN * 16 + BLUE, wk_call_color());
}

TEST_CASE("Blood lends memory, and sees what was written there", "[weak]")
{
    int64_t o[5];
    wk_call_outs(false, o, 5);
    EQ(41, o[0]); EQ(0, o[1]); EQ64(-5000000001LL, o[2]); EQ(GREEN, o[3]); EQ(10, o[4]);
    wk_call_outs(true, o, 5);
    EQ(80, o[0]); EQ(1, o[1]); EQ64(-10000000000LL, o[2]); EQ(BLUE, o[3]); EQ(18, o[4]);
    uint32_t u[6];
    wk_call_slices(false, u, 3);
    EQ(253, u[0]); EQ(8, u[1]); EQ(9, u[2]);
    wk_call_slices(true, u, 3);
    EQ(250320, u[0]); EQ(70, u[1]); EQ(80, u[2]);
    EQ(1, wk_call_handles(false)); EQ(2, wk_call_handles(true));
    EQ(1000, wk_call_cell(false)); EQ(4, wk_call_cell(true));
}

TEST_CASE("Blood passes and takes records", "[weak]")
{
    uint32_t u[6];
    wk_call_records(false, u, 5);
    EQ(20 + 30 + 9, u[0]); EQ(41, u[1]); EQ(10, u[2]); EQ(7, u[3]); EQ(1, u[4]);
    wk_call_records(true, u, 5);
    EQ(10040, u[0]); EQ(19, u[1]); EQ(70, u[2]); EQ(12, u[3]); EQ(1, u[4]);
    wk_call_results(u, 6);
    EQ(12, u[0]); EQ(108, u[1]); EQ(0x030201, u[2]); EQ(0x0A141E, u[3]); EQ(7, u[4]); EQ(0x10C, u[5]);
    wk_call_shape(u, 4);
    EQ(100003, u[0]); EQ(30040, u[1]); EQ(4003, u[2]); EQ(100023, u[3]);
    wk_call_maybe(u, 2);
    EQ(2003, u[0]); EQ(409, u[1]);
}

TEST_CASE("nothing in a default's body holds for the one that replaced it", "[weak]")
{
    /* The default answers 7 and touches nothing, so a compiler that read it would drop the calls. */
    EQ(203, wk_call_count());
    EQ(506, wk_call_count());
    EQ(203, wk_call_rare());
    EQ(506, wk_call_rare());
    /* From the other file, which `sharded` puts in another LLVM module. */
    EQ(809, wk_far_count());
    EQ(809, wk_far_rare());
    EQ(809, wk_far_fill());
    EQ(6, wk_far_stop());
    EQ((300 & 127) * 256 + 200, wk_far_byte(300));
    printf("padding: %u\n", (unsigned)wk_far_pad(1));
    EQ(809, wk_call_fill());
    /* The default never returns. */
    EQ(5, wk_call_stop());
    EQ(55, wk_call_sum(10));
}

TEST_CASE("the same definition runs from the hook's own file, through a function value, a plain function and a C callback", "[weak]")
{
    EQ((300 & 127) * 256 + 200, wk_near(300));
    s_touched = 0;
    EQ(201, wk_call_value(false, 1));
    EQ(1 + 101, s_touched);
    EQ(15, wk_call_value(true, 1));
    EQ(101008, wk_call_relay(1));
    EQ(101008, wk_call_callback(1));
    EQ(1 + 101 + 1 + 1, s_touched);
}

TEST_CASE("an archive's definition wins once its object is linked, and only then", "[weak]")
{
    EQ(3, elsewhere_needed());
    EQ(2, wk_win_pulled());
    EQ(1, wk_def_unpulled());
    EQ(2 * 16 + 1, wk_call_archive());
}

TEST_CASE("of two Blood exports of one name the strong one wins, and the first of two weak ones", "[weak]")
{
    uint32_t first = wk_twin_weak();
    printf("the linker kept twin %u's\n", (unsigned)first);
    EQ(2, wk_twin_strong());
    EQ(2 * 16 + first, wk_call_twins());
    EQ(2 * 16 + first, wk_twin_calls());
}

static uint32_t IRAM_ATTR NOINLINE_ATTR without_flash(void)
{
    spi_flash_disable_interrupts_caches_and_other_cpu();
    uint32_t got = wk_call_iram(4);
    spi_flash_enable_interrupts_caches_and_other_cpu();
    return got;
}
TEST_CASE("a Blood caller in IRAM reaches both with the flash cache off", "[weak]")
{
    EQ(5 * 256 + 6, without_flash());
}

void app_main(void) { unity_run_menu(); }
