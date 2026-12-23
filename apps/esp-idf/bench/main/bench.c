/* Cycles and stack of the four ported files' functions, the same source against gcc's C and against Blood's. */
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/ringbuf.h"
#include "driver/gpio.h"
#include "driver/gptimer.h"
#include "esp_cpu.h"
#include "soc/gpio_struct.h"
#include "esp_log.h"
#include "esp_private/wifi_os_adapter.h"

extern wifi_osi_funcs_t g_wifi_osi_funcs;
#define PIN 18
static RingbufHandle_t s_ring;
static gptimer_handle_t s_timer;
static uint8_t s_item[64];
static volatile uint32_t s_isr_at;
static void IRAM_ATTR on_edge(void *arg) { s_isr_at = esp_cpu_get_cycle_count(); }

static void ring_32(void)
{
    size_t n;
    xRingbufferSend(s_ring, s_item, 32, 0);
    void *p = xRingbufferReceive(s_ring, &n, 0);
    vRingbufferReturnItem(s_ring, p);
}
static void gpio_level(void) { gpio_set_level(PIN, 1); gpio_set_level(PIN, 0); }
static void gpio_setup(void) { gpio_set_direction(PIN, GPIO_MODE_INPUT_OUTPUT); gpio_set_pull_mode(PIN, GPIO_FLOATING); }
static void timer_count(void) { uint64_t v; gptimer_get_raw_count(s_timer, &v); }
static void timer_run(void) { gptimer_start(s_timer); gptimer_stop(s_timer); }
static void osi_queue(void)
{
    static uint32_t v;
    static void *q;
    if (!q) q = g_wifi_osi_funcs._queue_create(4, 4);
    g_wifi_osi_funcs._queue_send(q, &v, 0);
    g_wifi_osi_funcs._queue_recv(q, &v, 0);
}
static const struct { const char *name; void (*fn)(void); } BENCH[] = {
    {"ring buffer: send, receive, return 32 bytes", ring_32}, {"gpio_set_level, twice", gpio_level}, {"gpio direction and pull", gpio_setup},
    {"gptimer_get_raw_count", timer_count}, {"gptimer start and stop", timer_run}, {"Wi-Fi OS queue send and receive", osi_queue},
};

static volatile TaskHandle_t s_waiter;
static volatile unsigned s_left;
static void stack_task(void *fn)
{
    ((void (*)(void))fn)();
    s_left = uxTaskGetStackHighWaterMark(NULL);
    xTaskNotifyGive(s_waiter);
    vTaskDelay(portMAX_DELAY);
}
static void empty(void) {}
static unsigned stack_of(void (*fn)(void))
{
    TaskHandle_t t;
    s_waiter = xTaskGetCurrentTaskHandle();
    xTaskCreatePinnedToCore(stack_task, "s", 4096, fn, 5, &t, 0);
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    vTaskDelete(t);
    return 4096 - s_left;
}

void app_main(void)
{
    esp_log_level_set("*", ESP_LOG_WARN);
    s_ring = xRingbufferCreate(1024, RINGBUF_TYPE_NOSPLIT);
    gpio_reset_pin(PIN);
    gpio_set_direction(PIN, GPIO_MODE_INPUT_OUTPUT);
    gptimer_config_t cfg = { .clk_src = GPTIMER_CLK_SRC_DEFAULT, .direction = GPTIMER_COUNT_UP, .resolution_hz = 1000000 };
    ESP_ERROR_CHECK(gptimer_new_timer(&cfg, &s_timer));
    ESP_ERROR_CHECK(gptimer_enable(s_timer));
    printf("BENCH-BEGIN\n");
    unsigned base = stack_of(empty);
    for (int i = 0; i < sizeof(BENCH) / sizeof(BENCH[0]); i++) {
        uint32_t best = UINT32_MAX;
        for (int k = 0; k < 200; k++) {
            portDISABLE_INTERRUPTS();
            uint32_t t = esp_cpu_get_cycle_count();
            BENCH[i].fn();
            t = esp_cpu_get_cycle_count() - t;
            portENABLE_INTERRUPTS();
            if (t < best) best = t;
        }
        printf("%s\t%lu cycles\t%u bytes of stack\n", BENCH[i].name, (unsigned long)best, stack_of(BENCH[i].fn) - base);
    }
    gpio_install_isr_service(0);
    gpio_isr_handler_add(PIN, on_edge, NULL);
    gpio_set_intr_type(PIN, GPIO_INTR_POSEDGE);
    gpio_intr_enable(PIN);
    uint32_t best = UINT32_MAX;
    for (int k = 0; k < 200; k++) {
        s_isr_at = 0;
        uint32_t t = esp_cpu_get_cycle_count();
        GPIO.out_w1ts = 1 << PIN;
        while (!s_isr_at) {}
        t = s_isr_at - t;
        GPIO.out_w1tc = 1 << PIN;
        if (t < best) best = t;
    }
    printf("GPIO edge to handler\t%lu cycles\t\nBENCH-END\n", (unsigned long)best);
}
