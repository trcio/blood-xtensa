/* Unity cases for Blood's runtime on ESP-IDF. Blood's side is ../blood/runtime.blood. */
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "esp_heap_caps.h"
#include "unity.h"
#include "unity_test_runner.h"

uint32_t rt_heap_churn(uint32_t rounds);
uint32_t rt_heap_hold(uint32_t n);
uint32_t rt_trap_index(uint32_t i);
uint32_t rt_trap_overflow(uint32_t a);
uint32_t rt_trap_divide(uint32_t a, uint32_t b);
bool rt_atomics(uint32_t times);
uint32_t rt_mutex(uint32_t times);

static size_t s_free_before, s_free_inside;
static volatile int s_holding;
void rt_test_step(uint32_t x)
{
    s_free_inside = heap_caps_get_free_size(MALLOC_CAP_8BIT);
    if (s_holding) {
        vTaskDelay(1);
    }
}

typedef struct { void (*fn)(void *ctx, uint32_t task); void *ctx; uint32_t index; SemaphoreHandle_t done; UBaseType_t stack_left; } job_t;
static void worker(void *p)
{
    job_t *j = p;
    j->fn(j->ctx, j->index);
    j->stack_left = uxTaskGetStackHighWaterMark(NULL);
    xSemaphoreGive(j->done);
    vTaskDelay(portMAX_DELAY);
}
#define TASKS 4
void rt_test_on_tasks(void (*fn)(void *, uint32_t), void *ctx)
{
    job_t jobs[TASKS];
    TaskHandle_t t[TASKS];
    SemaphoreHandle_t done = xSemaphoreCreateCounting(TASKS, 0);
    for (int i = 0; i < TASKS; i++) {
        jobs[i] = (job_t) { .fn = fn, .ctx = ctx, .index = i, .done = done };
        TEST_ASSERT(xTaskCreatePinnedToCore(worker, "w", 4096, &jobs[i], 5, &t[i], i % portNUM_PROCESSORS));
    }
    for (int i = 0; i < TASKS; i++) {
        TEST_ASSERT(xSemaphoreTake(done, pdMS_TO_TICKS(60000)));
    }
    for (int i = 0; i < TASKS; i++) {
        vTaskDelete(t[i]);
        printf("task %d: %u bytes of its 4096-byte stack never used\n", i, (unsigned)jobs[i].stack_left);
    }
    vTaskDelay(20);
    vSemaphoreDelete(done);
}

TEST_CASE("Blood allocates from IDF's heap and gives it all back", "[blood]")
{
    heap_caps_check_integrity_all(true);
    s_free_before = heap_caps_get_free_size(MALLOC_CAP_8BIT);
    TEST_ASSERT_EQUAL(39 * 32640 + 120, rt_heap_hold(10000));
    printf("held 10000: %u bytes of heap\n", (unsigned)(s_free_before - s_free_inside));
    TEST_ASSERT_GREATER_OR_EQUAL(10000, s_free_before - s_free_inside);
    TEST_ASSERT_LESS_THAN(12000, s_free_before - s_free_inside);
    uint32_t a = rt_heap_churn(5), b = rt_heap_churn(5);
    TEST_ASSERT_EQUAL_HEX32(a, b);
    TEST_ASSERT_EQUAL(s_free_before, heap_caps_get_free_size(MALLOC_CAP_8BIT));
    TEST_ASSERT(heap_caps_check_integrity_all(true));
}

static uint32_t s_churned[TASKS];
static void churn(void *ctx, uint32_t task) { s_churned[task] = rt_heap_churn(20); }

TEST_CASE("Blood allocates from four tasks on both cores", "[blood]")
{
    uint32_t want = rt_heap_churn(20);
    size_t before = heap_caps_get_free_size(MALLOC_CAP_8BIT);
    rt_test_on_tasks(churn, NULL);
    for (int i = 0; i < TASKS; i++) {
        TEST_ASSERT_EQUAL_HEX32(want, s_churned[i]);
    }
    TEST_ASSERT_EQUAL(before, heap_caps_get_free_size(MALLOC_CAP_8BIT));
}

TEST_CASE("32-bit and 64-bit atomics add up across cores", "[blood]")
{
    TEST_ASSERT(rt_atomics(50000));
}

TEST_CASE("std.sync.Mutex holds, parks and wakes across cores", "[blood]")
{
    s_holding = 1;
    uint32_t total = rt_mutex(20000);
    s_holding = 0;
    TEST_ASSERT_EQUAL_UINT32(80000, total);
}

TEST_CASE("trap: index out of bounds", "[trap]") { rt_trap_index(3); }
TEST_CASE("trap: overflow", "[trap]") { rt_trap_overflow(UINT32_MAX); }
TEST_CASE("trap: division by zero", "[trap]") { rt_trap_divide(7, 0); }

void app_main(void) { unity_run_menu(); }
