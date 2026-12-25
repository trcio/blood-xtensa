/* Cycles of what the scheduler does most, the same source against gcc's C and against Blood's: the least and the median of
 * 501 runs, on core 0 with nothing else ready. A run that a tick or another interrupt fell into is among the slow ones. */
#include <stdio.h>
#include <stdlib.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "esp_cpu.h"
#include "esp_attr.h"

#define RUNS 501
static uint32_t s_cycles[RUNS];
static TaskHandle_t s_main, s_other;
static SemaphoreHandle_t s_semaphore, s_mutex;
static portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;
static volatile bool s_stop, s_stopped;

static int by_size(const void *a, const void *b) { return *(const uint32_t *)a < *(const uint32_t *)b ? -1 : *(const uint32_t *)a > *(const uint32_t *)b; }
static void report(const char *name)
{
    qsort(s_cycles, RUNS, 4, by_size);
    printf("%-58s %6lu %6lu\n", name, (unsigned long)s_cycles[0], (unsigned long)s_cycles[RUNS / 2]);
}
#define TIMES(name, code) do { \
        for (int i = 0; i < RUNS; i++) { uint32_t t = esp_cpu_get_cycle_count(); code; s_cycles[i] = esp_cpu_get_cycle_count() - t; } \
        report(name); \
    } while (0)
/* With interrupts masked, for what never switches. */
#define MASKED(name, before, code) do { \
        for (int i = 0; i < RUNS; i++) { \
            before; portDISABLE_INTERRUPTS(); uint32_t t = esp_cpu_get_cycle_count(); code; s_cycles[i] = esp_cpu_get_cycle_count() - t; portENABLE_INTERRUPTS(); } \
        report(name); \
    } while (0)

static void yielder(void *arg) { while (!s_stop) taskYIELD(); s_stopped = true; vTaskSuspend(NULL); }
static void answerer(void *arg) { for (;;) { ulTaskNotifyTake(pdTRUE, portMAX_DELAY); xTaskNotifyGive(s_main); } }
static void sleeper(void *arg) { for (;;) ulTaskNotifyTake(pdTRUE, portMAX_DELAY); }
static void giver(void *arg) { for (;;) { ulTaskNotifyTake(pdTRUE, portMAX_DELAY); xSemaphoreGive(s_semaphore); } }
static void nothing(void *arg) { vTaskDelete(NULL); }

static void start(TaskFunction_t f, int priority, int core)
{
    xTaskCreatePinnedToCore(f, "other", 3072, NULL, priority, &s_other, core);
    vTaskDelay(2);
}
static void end(void) { vTaskDelete(s_other); vTaskDelay(2); }

void app_main(void)
{
    s_main = xTaskGetCurrentTaskHandle();
    s_semaphore = xSemaphoreCreateBinary();
    s_mutex = xSemaphoreCreateMutex();
    vTaskPrioritySet(NULL, 10);
    printf("BENCH-BEGIN\n%-58s %6s %6s\n", "cycles", "least", "median");

    MASKED("critical section, enter and exit", , { portENTER_CRITICAL(&s_mux); portEXIT_CRITICAL(&s_mux); });
    MASKED("xTaskGetCurrentTaskHandle", , { (void)xTaskGetCurrentTaskHandle(); });
    MASKED("__getreent, what errno costs", , { (void)__getreent(); });
    MASKED("notify itself, no switch", ulTaskNotifyTake(pdTRUE, 0), xTaskNotifyGive(s_main));
    MASKED("notify itself, as from an interrupt", ulTaskNotifyTake(pdTRUE, 0), vTaskNotifyGiveFromISR(s_main, NULL));
    MASKED("take a notification that is there", xTaskNotifyGive(s_main), ulTaskNotifyTake(pdTRUE, 0));
    MASKED("semaphore, give and take", , { xSemaphoreGive(s_semaphore); xSemaphoreTake(s_semaphore, 0); });
    MASKED("mutex, take and give", , { xSemaphoreTake(s_mutex, 0); xSemaphoreGive(s_mutex); });
    MASKED("xTaskIncrementTick, nobody to wake", , (void)xTaskIncrementTick());
    TIMES("vTaskSuspendAll and xTaskResumeAll", { vTaskSuspendAll(); xTaskResumeAll(); });
    TIMES("vTaskPrioritySet, up and down", { vTaskPrioritySet(NULL, 11); vTaskPrioritySet(NULL, 10); });
    TIMES("yield with no other task", taskYIELD());

    start(yielder, 10, 0);
    TIMES("yield to another task and back", taskYIELD());
    s_stop = true;
    while (!s_stopped) taskYIELD();
    end();

    start(sleeper, 5, 0);
    MASKED("wake a lower task from an interrupt, no switch", vTaskDelay(1), vTaskNotifyGiveFromISR(s_other, NULL));
    end();
    start(sleeper, 15, 0);
    TIMES("notify a higher task, which waits again", xTaskNotifyGive(s_other));
    end();
    start(answerer, 15, 0);
    TIMES("notify there and back, on one core", { xTaskNotifyGive(s_other); ulTaskNotifyTake(pdTRUE, portMAX_DELAY); });
    end();
    start(giver, 15, 0);
    TIMES("notify there, semaphore back, on one core", { xTaskNotifyGive(s_other); xSemaphoreTake(s_semaphore, portMAX_DELAY); });
    end();
#ifndef CONFIG_FREERTOS_UNICORE
    start(answerer, 15, 1);
    TIMES("notify there and back, across cores", { xTaskNotifyGive(s_other); ulTaskNotifyTake(pdTRUE, portMAX_DELAY); });
    end();
#endif
    TIMES("make a task that ends at once, and its idle clean-up", { xTaskCreatePinnedToCore(nothing, "n", 2048, NULL, 15, NULL, 0); });
    vTaskDelay(10);
    printf("BENCH-END\n");
}
