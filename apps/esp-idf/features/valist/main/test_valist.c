/* Unity cases for Blood functions with C's `...` and va_list. Blood's side is ../blood/valist.blood. */
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "unity.h"
#include "unity_test_runner.h"

int vl_snprintf(char *out, size_t size, const char *format, ...) __attribute__((format(printf, 3, 4)));
int64_t vl_widened(...);
uint32_t vl_vsum(uint32_t (*f)(uint32_t, va_list), uint32_t n, va_list args);
uint32_t vl_join(char *out, uint32_t n, ...);
uint32_t vl_nested(uint32_t depth, ...);
int vl_hook(const char *format, va_list args);

uint32_t vl_c_vsum(uint32_t n, va_list args)
{
    uint32_t sum = 0;
    while (n--) {
        sum += va_arg(args, uint32_t);
    }
    return sum;
}

static char s_line[128];
char *vl_c_buffer(void) { return s_line; }

#define SAME(format, ...) do { \
        char want[160], got[160]; \
        int n = snprintf(want, sizeof(want), format, __VA_ARGS__); \
        TEST_ASSERT_EQUAL(n, vl_snprintf(got, sizeof(got), format, __VA_ARGS__)); \
        TEST_ASSERT_EQUAL_STRING(want, got); \
    } while (0)

TEST_CASE("a variadic Blood function passes its arguments on to C's printf", "[blood]")
{
    SAME("%s", "one");
    SAME("%d %u %x %c", -7, 4000000000u, 0xbeef, 'q');
    SAME("%lld", -1234567890123LL);
    SAME("%d %lld", 5, -1234567890123LL);
    SAME("%.3f %d %.6e", 3.25, 9, -1.0e-7);
    SAME("%s %d %lld %s %.2f %u %llx %c %s", "mixed", -1, 1LL << 40, "text", 2.5, 77u, 0xfedcba9876543210ULL, 'z', "end");
    SAME("%*.*f|%-8s|%p", 9, 3, 1.0 / 3, "pad", (void *)s_line);
}

TEST_CASE("a variadic Blood function reads each C type that is widened", "[blood]")
{
    bool flag = true;
    signed char small = -5;
    short number = -300;
    unsigned char big = 250;
    float ratio = 1000.0f;
    TEST_ASSERT(vl_widened(flag, small, number, big, ratio, -5000000000LL) == 1 - 50 - 300000 + 250 + 1000 - 5000000000LL);
}

static uint32_t pass_list(uint32_t n, ...)
{
    va_list args;
    va_start(args, n);
    uint32_t first = va_arg(args, uint32_t);
    uint32_t sum = vl_vsum(vl_c_vsum, n - 1, args);
    // This list is where it was: only Blood's copy moved.
    uint32_t again = vl_c_vsum(n - 1, args);
    va_end(args);
    return sum == again ? first + sum : 0;
}

TEST_CASE("Blood reads a va_list and lends it to C, and neither moves the other's", "[blood]")
{
    TEST_ASSERT_EQUAL(1 + 2, pass_list(2, 1, 2));
    TEST_ASSERT_EQUAL(15, pass_list(5, 1, 2, 3, 4, 5));
    TEST_ASSERT_EQUAL(78, pass_list(12, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12));
}

TEST_CASE("a variadic Blood function that allocates gives everything back", "[blood]")
{
    char out[128];
    vl_join(out, 1, "warm up");
    size_t before = heap_caps_get_free_size(MALLOC_CAP_8BIT);
    TEST_ASSERT_EQUAL(35, vl_join(out, 7, "one ", "two ", "three ", "four ", "five ", "six ", "seven!!"));
    TEST_ASSERT_EQUAL_STRING("one two three four five six seven!!", out);
    TEST_ASSERT_EQUAL(before, heap_caps_get_free_size(MALLOC_CAP_8BIT));
}

TEST_CASE("a list survives deep calls and large frames", "[blood]")
{
    // What nested() folds, innermost call first: rest * 3 + depth + argument.
    uint32_t want = 0;
    for (uint32_t depth = 0; depth <= 4; depth++) {
        want = want * 3 + depth + (depth + 1) * 9;
    }
    TEST_ASSERT_EQUAL(want, vl_nested(4, 9, 18, 27, 36, 45));
    want = 0;
    for (uint32_t depth = 0; depth <= 9; depth++) {
        want = want * 3 + depth + (depth + 1) * 9;
    }
    TEST_ASSERT_EQUAL(want, vl_nested(9, 9, 18, 27, 36, 45, 54, 63, 72, 81, 90));
}

TEST_CASE("IDF's logger calls a Blood function through its vprintf pointer", "[blood]")
{
    vprintf_like_t before = esp_log_set_vprintf(vl_hook);
    esp_log_write(ESP_LOG_ERROR, "valist", "%s took %d ms, %.1f%% of %lld", "it", 42, 12.5, 336LL);
    esp_log_set_vprintf(before);
    TEST_ASSERT_EQUAL_STRING("it took 42 ms, 12.5% of 336", s_line);
}

static void log_list(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    esp_log_writev(ESP_LOG_ERROR, "valist", format, args);
    va_end(args);
}

TEST_CASE("esp_log_writev hands a Blood function the list it was given", "[blood]")
{
    vprintf_like_t before = esp_log_set_vprintf(vl_hook);
    log_list("%d %s %.2f %lld %u %d", 1, "two", 3.25, 4000000000000LL, 5u, 6);
    TEST_ASSERT_EQUAL_PTR(vl_hook, esp_log_set_vprintf(before));
    TEST_ASSERT_EQUAL_STRING("1 two 3.25 4000000000000 5 6", s_line);
}

void app_main(void) { unity_run_menu(); }
