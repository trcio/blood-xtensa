// UART 1 with its transmitter joined to its receiver, by the peripheral's own loop. UART 0 is the console.
#include <string.h>
#include "driver/gpio.h"
#include "driver/uart.h"
#include "driver/uart_select.h"
#include "esp_attr.h"
#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "unity.h"
#include "unity_test_runner.h"

#define P UART_NUM_1
static QueueHandle_t s_events;
static void up(int baud, int rx, int tx)
{
    if (uart_is_driver_installed(P)) uart_driver_delete(P);  // a case before this one failed
    TEST_ESP_OK(uart_driver_install(P, rx, tx, 30, &s_events, 0));
    uart_config_t c = { .baud_rate = baud, .data_bits = UART_DATA_8_BITS, .parity = UART_PARITY_DISABLE, .stop_bits = UART_STOP_BITS_1 };
    TEST_ESP_OK(uart_param_config(P, &c));
    TEST_ESP_OK(uart_set_loop_back(P, true));
    vTaskDelay(2);
    TEST_ESP_OK(uart_flush(P));
    xQueueReset(s_events);
}
static void down(void) { TEST_ESP_OK(uart_driver_delete(P)); TEST_ASSERT_FALSE(uart_is_driver_installed(P)); }
static int count(uart_event_type_t type, size_t *bytes)
{
    uart_event_t e;
    int n = 0;
    if (bytes) *bytes = 0;
    while (xQueueReceive(s_events, &e, 0)) if (e.type == type) { n++; if (bytes) *bytes += e.size; }
    return n;
}
static uint8_t s_out[1200], s_in[1200];
static void fill(void) { for (int i = 0; i < sizeof(s_out); i++) s_out[i] = i * 31 + (i >> 8); }

TEST_CASE("settings read back, and bad ones refused", "[settings]")
{
    up(115200, 256, 0);
    uart_word_length_t w; uart_stop_bits_t s; uart_parity_t p; uart_hw_flowcontrol_t f; uint32_t baud; int thr;
    for (int i = UART_DATA_5_BITS; i < UART_DATA_BITS_MAX; i++) { TEST_ESP_OK(uart_set_word_length(P, i)); TEST_ESP_OK(uart_get_word_length(P, &w)); TEST_ASSERT_EQUAL(i, w); }
    for (int i = UART_STOP_BITS_1; i < UART_STOP_BITS_MAX; i++) { TEST_ESP_OK(uart_set_stop_bits(P, i)); TEST_ESP_OK(uart_get_stop_bits(P, &s)); TEST_ASSERT_EQUAL(i, s); }
    const uart_parity_t ps[] = { UART_PARITY_EVEN, UART_PARITY_ODD, UART_PARITY_DISABLE };
    for (int i = 0; i < 3; i++) { TEST_ESP_OK(uart_set_parity(P, ps[i])); TEST_ESP_OK(uart_get_parity(P, &p)); TEST_ASSERT_EQUAL(ps[i], p); }
    for (int i = 0; i < UART_HW_FLOWCTRL_MAX; i++) { TEST_ESP_OK(uart_set_hw_flow_ctrl(P, i, 100)); TEST_ESP_OK(uart_get_hw_flow_ctrl(P, &f)); TEST_ASSERT_EQUAL(i, f); }
    TEST_ESP_ERR(ESP_FAIL, uart_set_rts(P, 1));
    TEST_ESP_ERR(ESP_ERR_INVALID_ARG, uart_set_mode(P, UART_MODE_RS485_HALF_DUPLEX));
    TEST_ESP_OK(uart_set_hw_flow_ctrl(P, UART_HW_FLOWCTRL_DISABLE, 0));
    TEST_ESP_OK(uart_set_rts(P, 1));
    TEST_ESP_OK(uart_set_dtr(P, 1));
    const uint32_t rates[] = { 77, 1200, 9600, 115200, 921600, 5000000 };
    for (int i = 0; i < 6; i++) { TEST_ESP_OK(uart_set_baudrate(P, rates[i])); TEST_ESP_OK(uart_get_baudrate(P, &baud)); TEST_ASSERT_UINT32_WITHIN(rates[i] / 100 + 1, rates[i], baud); }
    TEST_ESP_ERR(ESP_FAIL, uart_set_baudrate(P, 0));
    TEST_ESP_ERR(ESP_FAIL, uart_set_baudrate(P, 76));
    for (int i = 3; i <= 1000; i += 997) { TEST_ESP_OK(uart_set_wakeup_threshold(P, i)); TEST_ESP_OK(uart_get_wakeup_threshold(P, &thr)); TEST_ASSERT_EQUAL(i, thr); }
    TEST_ESP_ERR(ESP_ERR_INVALID_ARG, uart_set_wakeup_threshold(P, 2));
    TEST_ESP_ERR(ESP_ERR_INVALID_ARG, uart_set_wakeup_threshold(P, 0x400));
    TEST_ESP_ERR(ESP_FAIL, uart_set_word_length(P, 4));
    TEST_ESP_ERR(ESP_FAIL, uart_set_stop_bits(P, 4));
    TEST_ESP_ERR(ESP_FAIL, uart_set_parity(3, 0));
    TEST_ESP_ERR(ESP_FAIL, uart_set_hw_flow_ctrl(P, 0, 128));
    TEST_ESP_ERR(ESP_FAIL, uart_set_hw_flow_ctrl(P, 4, 1));
    TEST_ESP_ERR(ESP_FAIL, uart_set_sw_flow_ctrl(P, true, 128, 1));
    TEST_ESP_OK(uart_set_sw_flow_ctrl(P, true, 20, 100));
    TEST_ESP_OK(uart_set_sw_flow_ctrl(P, false, 20, 100));
    TEST_ESP_ERR(ESP_FAIL, uart_set_tx_idle_num(P, 0x400));
    TEST_ESP_OK(uart_set_tx_idle_num(P, 0x3FF));
    TEST_ESP_ERR(ESP_ERR_INVALID_ARG, uart_set_rx_full_threshold(P, 127));
    TEST_ESP_OK(uart_set_rx_full_threshold(P, 126));
    TEST_ESP_ERR(ESP_ERR_INVALID_ARG, uart_set_tx_empty_threshold(P, 0));
    TEST_ESP_OK(uart_set_tx_empty_threshold(P, 1));
    // 8 bits and 2 stop bits are 11 with the start: the register's 127 * 8 bits are 92 symbols.
    TEST_ESP_OK(uart_set_rx_timeout(P, 92));
    TEST_ESP_ERR(ESP_ERR_INVALID_ARG, uart_set_rx_timeout(P, 93));
    bool flag;
    TEST_ESP_ERR(ESP_ERR_INVALID_ARG, uart_get_collision_flag(P, &flag));
    TEST_ESP_ERR(ESP_FAIL, uart_driver_install(P, 256, 0, 0, NULL, 0));
    TEST_ESP_ERR(ESP_FAIL, uart_driver_install(UART_NUM_2, 128, 0, 0, NULL, 0));
    TEST_ESP_ERR(ESP_FAIL, uart_driver_install(UART_NUM_2, 129, 128, 0, NULL, 0));
    TEST_ESP_ERR(ESP_FAIL, uart_set_pin(P, 34, -1, -1, -1));
    TEST_ESP_ERR(ESP_FAIL, uart_set_pin(P, -1, 24, -1, -1));
    TEST_ASSERT_EQUAL(-1, uart_write_bytes(UART_NUM_2, "x", 1));
    TEST_ASSERT_EQUAL(-1, uart_read_bytes(UART_NUM_2, s_in, 1, 0));
    TEST_ASSERT_EQUAL(-1, uart_write_bytes_with_break(P, "x", 1, 256));
    TEST_ASSERT_EQUAL(-1, uart_pattern_pop_pos(UART_NUM_2));
    TEST_ESP_OK(uart_driver_delete(UART_NUM_2));
    down();
}

TEST_CASE("nothing leaks", "[settings]")
{
    up(115200, 256, 256);
    down();
    size_t before = heap_caps_get_free_size(MALLOC_CAP_DEFAULT);
    for (int i = 0; i < 20; i++) { up(115200, 256, 256); down(); }
    TEST_ASSERT_EQUAL(before, heap_caps_get_free_size(MALLOC_CAP_DEFAULT));
}

TEST_CASE("a pattern's place, as bytes are read from in front of it", "[line]")
{
    up(115200, 512, 0);
    TEST_ESP_OK(uart_enable_pattern_det_baud_intr(P, '+', 3, 9, 0, 0));
    TEST_ESP_OK(uart_pattern_queue_reset(P, 4));
    uart_write_bytes(P, "hello+++", 8);
    vTaskDelay(10);
    TEST_ASSERT_EQUAL(1, count(UART_PATTERN_DET, NULL));
    uart_write_bytes(P, "ab+++", 5);
    vTaskDelay(10);
    TEST_ASSERT_EQUAL(1, count(UART_PATTERN_DET, NULL));
    TEST_ASSERT_EQUAL(5, uart_pattern_get_pos(P));
    TEST_ASSERT_EQUAL(4, uart_read_bytes(P, s_in, 4, 10));
    TEST_ASSERT_EQUAL(1, uart_pattern_pop_pos(P));
    TEST_ASSERT_EQUAL(6, uart_pattern_get_pos(P));
    TEST_ASSERT_EQUAL(6, uart_read_bytes(P, s_in, 6, 10));
    TEST_ASSERT_EQUAL_MEMORY("o+++ab", s_in, 6);
    TEST_ASSERT_EQUAL(0, uart_pattern_pop_pos(P));
    TEST_ASSERT_EQUAL(-1, uart_pattern_pop_pos(P));
    // The queue holds one fewer than its length, and places read past are dropped.
    for (int i = 0; i < 5; i++) { uart_write_bytes(P, "+++", 3); vTaskDelay(10); }
    TEST_ASSERT_EQUAL(3, uart_pattern_get_pos(P));
    TEST_ASSERT_EQUAL(4, uart_read_bytes(P, s_in, 4, 10));
    TEST_ASSERT_EQUAL(2, uart_pattern_pop_pos(P));
    TEST_ASSERT_EQUAL(5, uart_pattern_pop_pos(P));
    TEST_ASSERT_EQUAL(-1, uart_pattern_pop_pos(P));
    TEST_ESP_OK(uart_disable_pattern_det_intr(P));
    down();
}

TEST_CASE("a full buffer keeps what comes until there is room", "[line]")
{
    fill();
    up(115200, 256, 0);
    // 240 bytes fit in pieces of 120. The rest wait outside the buffer and in the FIFO.
    TEST_ASSERT_EQUAL(360, uart_write_bytes(P, s_out, 360));
    TEST_ESP_OK(uart_wait_tx_done(P, 200));
    vTaskDelay(5);
    size_t n;
    TEST_ESP_OK(uart_get_buffered_data_len(P, &n));
    TEST_ASSERT_EQUAL(240, n);
    TEST_ASSERT_EQUAL(1, count(UART_BUFFER_FULL, NULL));
    TEST_ASSERT_EQUAL(360, uart_read_bytes(P, s_in, 1000, 20));
    TEST_ASSERT_EQUAL_HEX8_ARRAY(s_out, s_in, 360);
    // Far too much: the FIFO overflows and is emptied, and the port goes on after it.
    TEST_ASSERT_EQUAL(1000, uart_write_bytes(P, s_out, 1000));
    TEST_ESP_OK(uart_wait_tx_done(P, 200));
    TEST_ASSERT_GREATER_THAN(0, count(UART_FIFO_OVF, NULL));
    TEST_ASSERT_GREATER_OR_EQUAL(360, uart_read_bytes(P, s_in, 1000, 20));
    TEST_ASSERT_EQUAL_HEX8_ARRAY(s_out, s_in, 360);
    TEST_ESP_OK(uart_flush_input(P));
    TEST_ASSERT_EQUAL(50, uart_write_bytes(P, s_out + 7, 50));
    TEST_ASSERT_EQUAL(50, uart_read_bytes(P, s_in, 50, 50));
    TEST_ASSERT_EQUAL_HEX8_ARRAY(s_out + 7, s_in, 50);
    down();
}

TEST_CASE("events say how much came, and whether the line rested", "[line]")
{
    fill();
    up(115200, 1024, 0);
    uart_write_bytes(P, s_out, 130);
    vTaskDelay(20);
    uart_event_t e;
    TEST_ASSERT_TRUE(xQueueReceive(s_events, &e, 0));
    TEST_ASSERT_EQUAL(UART_DATA, e.type); TEST_ASSERT_EQUAL(120, e.size); TEST_ASSERT_FALSE(e.timeout_flag);
    TEST_ASSERT_TRUE(xQueueReceive(s_events, &e, 0));
    TEST_ASSERT_EQUAL(UART_DATA, e.type); TEST_ASSERT_EQUAL(10, e.size); TEST_ASSERT_TRUE(e.timeout_flag);
    // Exactly full, there is no timeout to come unless a byte is always left for it.
    uart_write_bytes(P, s_out, 120);
    vTaskDelay(20);
    TEST_ASSERT_TRUE(xQueueReceive(s_events, &e, 0));
    TEST_ASSERT_EQUAL(120, e.size); TEST_ASSERT_FALSE(xQueueReceive(s_events, &e, 0));
    uart_set_always_rx_timeout(P, true);
    uart_write_bytes(P, s_out, 120);
    vTaskDelay(20);
    TEST_ASSERT_TRUE(xQueueReceive(s_events, &e, 0));
    TEST_ASSERT_EQUAL(119, e.size); TEST_ASSERT_FALSE(e.timeout_flag);
    TEST_ASSERT_TRUE(xQueueReceive(s_events, &e, 0));
    TEST_ASSERT_EQUAL(1, e.size); TEST_ASSERT_TRUE(e.timeout_flag);
    down();
}

TEST_CASE("breaks, with and without a transmit buffer", "[line]")
{
    fill();
    for (int tx = 0; tx <= 512; tx += 512) {
        up(115200, 1024, tx);
        const int bits[] = { 5, 11, 20, 100, 255 };
        for (int i = 0; i < 5; i++) {
            TEST_ASSERT_EQUAL(40, uart_write_bytes_with_break(P, s_out + 40 * i, 40, bits[i]));
            vTaskDelay(20);
            // Shorter than a byte, it is none: the receiver hears a start bit, four zeros and the line at rest, 0xF0.
            TEST_ASSERT_EQUAL(bits[i] > 5, count(UART_BREAK, NULL));
        }
        TEST_ASSERT_EQUAL(30, uart_write_bytes_with_break(P, s_out + 200, 30, 100));
        TEST_ASSERT_EQUAL(5, uart_write_bytes(P, s_out + 230, 5));
        vTaskDelay(40);
        int n = uart_read_bytes(P, s_in, 1000, 20);
        // Each break is heard as a byte of zeros too.
        int k = 0;
        for (int i = 0; i < n; i++) if (k < 235 && s_in[i] == s_out[k]) k++; else TEST_ASSERT_EQUAL_HEX8(k == 40 ? 0xF0 : 0, s_in[i]);
        TEST_ASSERT_EQUAL(235, k);
        down();
    }
}

static volatile int s_notified[3];
static void IRAM_ATTR notified(uart_port_t port, uart_select_notif_t what, BaseType_t *woken) { if (port == P) s_notified[what]++; }

TEST_CASE("select's callback", "[line]")
{
    fill();
    up(115200, 1024, 512);
    memset((void *)s_notified, 0, sizeof(s_notified));
    uart_set_select_notif_callback(P, notified);
    TEST_ASSERT_NOT_NULL(uart_get_selectlock());
    for (int i = 0; i < 3; i++) uart_write_bytes(P, s_out, 10);
    vTaskDelay(20);
    TEST_ASSERT_EQUAL(3, s_notified[UART_SELECT_WRITE_NOTIF]);
    TEST_ASSERT_GREATER_THAN(0, s_notified[UART_SELECT_READ_NOTIF]);
    TEST_ASSERT_EQUAL(0, s_notified[UART_SELECT_ERROR_NOTIF]);
    size_t room;
    TEST_ESP_OK(uart_get_tx_buffer_free_size(P, &room));
    TEST_ASSERT_EQUAL(512, room);
    down();
}

#define RTS 22
TEST_CASE("half duplex takes the line and lets go of it", "[line]")
{
    fill();
    up(115200, 1024, 0);
    TEST_ESP_OK(uart_set_pin(P, 18, 19, RTS, UART_PIN_NO_CHANGE));
    gpio_input_enable(RTS);
    TEST_ESP_OK(uart_set_mode(P, UART_MODE_RS485_HALF_DUPLEX));
    TEST_ESP_OK(uart_set_loop_back(P, false));
    vTaskDelay(2);
    for (int i = 0; i < 3; i++) {
        TEST_ASSERT_EQUAL(0, gpio_get_level(RTS));
        uart_write_bytes(P, s_out, 60);
        TEST_ASSERT_EQUAL(1, gpio_get_level(RTS));
        TEST_ESP_OK(uart_wait_tx_done(P, 100));
        vTaskDelay(2);
        TEST_ASSERT_EQUAL(0, gpio_get_level(RTS));
    }
    bool collision = true;
    TEST_ESP_OK(uart_get_collision_flag(P, &collision));
    TEST_ASSERT_FALSE(collision);
    down();
}

TEST_CASE("waiting for the end gives up in time", "[line]")
{
    fill();
    up(9600, 1024, 1024);
    uart_write_bytes(P, s_out, 60);
    TEST_ESP_ERR(ESP_ERR_TIMEOUT, uart_wait_tx_done(P, 10));
    TEST_ESP_OK(uart_wait_tx_done(P, 200));
    TEST_ESP_OK(uart_wait_tx_done(P, 0));
    TEST_ESP_OK(uart_wait_tx_idle_polling(P));
    down();
}

// ---- every byte, once and in order, at full speed, in writes and reads of any size ----
static uint32_t rnd(uint32_t *s) { *s = *s * 1103515245 + 12345; return *s >> 8; }
#define TOTAL 200000
static SemaphoreHandle_t s_written;
static void writer(void *arg)
{
    static uint8_t piece[700];
    uint32_t s = 5, sent = 0;
    while (sent < TOTAL) {
        uint32_t n = 1 + rnd(&s) % sizeof(piece);
        if (n > TOTAL - sent) n = TOTAL - sent;
        for (uint32_t i = 0; i < n; i++) piece[i] = (sent + i) * 167 >> 3;
        TEST_ASSERT_EQUAL(n, uart_write_bytes(P, piece, n));
        sent += n;
    }
    xSemaphoreGive(s_written);
    vTaskDelete(NULL);
}
TEST_CASE("every byte arrives once and in order", "[line]")
{
    s_written = xSemaphoreCreateBinary();
    for (int round = 0; round < 4; round++) {
        up(2000000, 4096, round & 1 ? 1024 : 0);
        xTaskCreatePinnedToCore(writer, "writer", 3072, NULL, 6, NULL, round >> 1);
        uint32_t s = 9, got = 0;
        while (got < TOTAL) {
            int n = uart_read_bytes(P, s_in, 1 + rnd(&s) % sizeof(s_in), 5);
            TEST_ASSERT_GREATER_THAN(0, n);
            for (int i = 0; i < n; i++) if (s_in[i] != (uint8_t)((got + i) * 167 >> 3)) { printf("round %d, byte %lu\n", round, got + i); TEST_FAIL(); }
            got += n;
        }
        TEST_ASSERT_TRUE(xSemaphoreTake(s_written, 1000));
        size_t left;
        vTaskDelay(5);
        TEST_ESP_OK(uart_get_buffered_data_len(P, &left));
        TEST_ASSERT_EQUAL(0, left);
        down();
    }
    vSemaphoreDelete(s_written);
}

void app_main(void) { unity_run_menu(); }
