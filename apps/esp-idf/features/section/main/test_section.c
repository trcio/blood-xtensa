/* Unity cases for @c_static and @export with section:. Blood's side is ../blood/section.blood. */
#include <string.h>
#include "esp_attr.h"
#include "esp_memory_utils.h"
#include "esp_private/cache_utils.h"
#include "esp_private/startup_internal.h"
#include "esp_rom_sys.h"
#include "esp_sleep.h"
#include "esp_system.h"
#include "unity.h"
#include "unity_test_runner.h"

extern uint32_t blood_rtc_data[3], blood_rtc_zero[4], blood_rtc_bss[4], blood_rtc_noinit[2], blood_noinit[2], blood_runs[2];
extern uint32_t gcc_rtc_data[3], gcc_rtc_zero[4], gcc_rtc_bss[4], gcc_rtc_noinit[2], gcc_noinit[2], gcc_runs[2], gcc_saw_blood_run;
extern esp_system_init_fn_t esp_system_init_fn_blood_init;
esp_err_t blood_init(void);
void blood_constructor(void);
uint32_t blood_wake_stub(uint32_t x);
uint32_t gcc_wake_stub(uint32_t x);
uint32_t blood_iram_pick(uint32_t x);
uint32_t gcc_iram_pick(uint32_t x);
uint32_t blood_calls_pick(uint32_t x);
uint32_t blood_record_address(void);

/* The linker script's own bounds of each collection. */
extern uint32_t _rtc_text_start, _rtc_text_end, _rtc_data_start, _rtc_data_end, _rtc_bss_start, _rtc_bss_end;
extern uint32_t _rtc_noinit_start, _rtc_noinit_end, _noinit_start, _noinit_end, _iram_text_start, _iram_text_end;
extern esp_system_init_fn_t _esp_system_init_fn_array_start, _esp_system_init_fn_array_end;
extern void (*__init_array_start)(void), (*__init_array_end)(void);

#define INSIDE(p, name) TEST_ASSERT((uintptr_t)(p) >= (uintptr_t)&_##name##_start && (uintptr_t)(p) < (uintptr_t)&_##name##_end)

TEST_CASE("data is in the RTC, bss and noinit regions beside gcc's", "[section]")
{
    INSIDE(gcc_rtc_data, rtc_data);
    INSIDE(blood_rtc_data, rtc_data);
    INSIDE(gcc_rtc_zero, rtc_data);
    INSIDE(blood_rtc_zero, rtc_data);
    INSIDE(gcc_rtc_bss, rtc_bss);
    INSIDE(blood_rtc_bss, rtc_bss);
    INSIDE(gcc_rtc_noinit, rtc_noinit);
    INSIDE(blood_rtc_noinit, rtc_noinit);
    INSIDE(gcc_noinit, noinit);
    INSIDE(blood_noinit, noinit);
    TEST_ASSERT(esp_ptr_in_rtc_slow(blood_rtc_data));
    TEST_ASSERT_EQUAL_HEX32(0x12345678, blood_rtc_data[0]);
    TEST_ASSERT_EQUAL_PTR(blood_wake_stub, (void *)blood_rtc_data[2]);
    for (int i = 0; i < 4; i++) {
        TEST_ASSERT_EQUAL(0, blood_rtc_zero[i]);
        TEST_ASSERT_EQUAL(0, blood_rtc_bss[i]);
    }
}

TEST_CASE("an ESP_SYSTEM_INIT_FN record is gathered once, in priority order, and its function ran once", "[section]")
{
    int found = 0;
    for (esp_system_init_fn_t *p = &_esp_system_init_fn_array_start; p < &_esp_system_init_fn_array_end; p++) {
        TEST_ASSERT_NOT_NULL(p->fn);
        found += p->fn == blood_init;
    }
    TEST_ASSERT_EQUAL(1, found);
    INSIDE(&esp_system_init_fn_blood_init, esp_system_init_fn_array);
    TEST_ASSERT_EQUAL(ESP_SYSTEM_INIT_STAGE_SECONDARY, esp_system_init_fn_blood_init.stage);
    TEST_ASSERT_EQUAL(1, esp_system_init_fn_blood_init.cores);
    TEST_ASSERT_EQUAL_PTR(&esp_system_init_fn_blood_init, blood_record_address());
    TEST_ASSERT_EQUAL(1, gcc_runs[0]);
    TEST_ASSERT_EQUAL(1, blood_runs[0]);
    /* gcc's has priority 251, Blood's 250. */
    TEST_ASSERT_EQUAL(1, gcc_saw_blood_run);
}

TEST_CASE("a constructor is gathered once and ran once", "[section]")
{
    int found = 0;
    for (void (**p)(void) = &__init_array_start; p < &__init_array_end; p++) {
        TEST_ASSERT_NOT_NULL(*p);
        found += *p == blood_constructor;
    }
    TEST_ASSERT_EQUAL(1, found);
    TEST_ASSERT_EQUAL(1, gcc_runs[1]);
    TEST_ASSERT_EQUAL(1, blood_runs[1]);
}

TEST_CASE("a wake stub's code and literals are in RTC memory", "[section]")
{
    INSIDE(gcc_wake_stub, rtc_text);
    INSIDE(blood_wake_stub, rtc_text);
    TEST_ASSERT(esp_ptr_executable(blood_wake_stub));
    uint32_t before = blood_rtc_data[1];
    for (uint32_t x = 0; x < 1000; x += 37) {
        TEST_ASSERT_EQUAL_HEX32(gcc_wake_stub(x), blood_wake_stub(x));
    }
    TEST_ASSERT_EQUAL(before + 28, blood_rtc_data[1]);
}

/* On the chip, a read of flash in here is a cache error and a panic. QEMU lets it pass. */
static uint32_t IRAM_ATTR sum_with_cache_off(uint32_t (*pick)(uint32_t))
{
    uint32_t sum = 0;
    spi_flash_disable_interrupts_caches_and_other_cpu();
    for (uint32_t x = 0; x < 10; x++) {
        sum = sum * 31 + pick(x);
    }
    spi_flash_enable_interrupts_caches_and_other_cpu();
    return sum;
}

TEST_CASE("a function in IRAM runs with the flash cache off", "[section]")
{
    INSIDE(gcc_iram_pick, iram_text);
    INSIDE(blood_iram_pick, iram_text);
    TEST_ASSERT(esp_ptr_in_iram(blood_iram_pick));
    TEST_ASSERT_EQUAL_HEX32(sum_with_cache_off(gcc_iram_pick), sum_with_cache_off(blood_iram_pick));
    TEST_ASSERT_EQUAL_HEX32(gcc_iram_pick(3) + gcc_iram_pick(4), blood_calls_pick(3));
}

/* Unity runs a case with stages one restart at a time. */
static void fill_and_restart(void)
{
    blood_rtc_noinit[0] = gcc_rtc_noinit[0] = 0xCAFE0001;
    blood_noinit[1] = gcc_noinit[1] = 0xCAFE0002;
    blood_rtc_bss[2] = blood_rtc_zero[2] = 0xCAFE0003;
    esp_restart();
}

static void check_after_restart(void)
{
    TEST_ASSERT_EQUAL(ESP_RST_SW, esp_reset_reason());
    TEST_ASSERT_EQUAL_HEX32(0xCAFE0001, gcc_rtc_noinit[0]);
    TEST_ASSERT_EQUAL_HEX32(0xCAFE0001, blood_rtc_noinit[0]);
    TEST_ASSERT_EQUAL_HEX32(0xCAFE0002, gcc_noinit[1]);
    TEST_ASSERT_EQUAL_HEX32(0xCAFE0002, blood_noinit[1]);
    TEST_ASSERT_EQUAL(0, blood_rtc_bss[2]);
    TEST_ASSERT_EQUAL(0, blood_rtc_zero[2]);
}

TEST_CASE_MULTIPLE_STAGES("noinit data outlives a restart, bss and data don't", "[section][restart]", fill_and_restart, check_after_restart);

/* The ROM runs the stub before the flash is up, so code or a literal outside RTC memory never returns. */
static void RTC_IRAM_ATTR wake(void)
{
    blood_rtc_zero[1] = blood_wake_stub(5);
    esp_default_wake_deep_sleep();
}

static void sleep_with_stub(void)
{
    blood_rtc_data[1] = 40;
    blood_rtc_bss[3] = 0xCAFE0004;
    esp_set_deep_sleep_wake_stub(wake);
    esp_deep_sleep(200000);
}

static void check_after_sleep(void)
{
    TEST_ASSERT_EQUAL(ESP_RST_DEEPSLEEP, esp_reset_reason());
    TEST_ASSERT_EQUAL(41, blood_rtc_data[1]);
    TEST_ASSERT_EQUAL_HEX32(5u * 0x12345679u ^ 0x0BADCAFEu, blood_rtc_zero[1]);
    TEST_ASSERT_EQUAL_HEX32(0xCAFE0004, blood_rtc_bss[3]);
}

TEST_CASE_MULTIPLE_STAGES("the ROM runs a wake stub, and RTC data outlives deep sleep", "[section][deepsleep]", sleep_with_stub, check_after_sleep);

void app_main(void)
{
    unity_run_menu();
}
