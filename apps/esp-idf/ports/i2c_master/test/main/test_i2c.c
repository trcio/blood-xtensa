// Data over a real I2C bus, on one board: port 0 is the master and port 1 the slave. A pad takes one output signal, so
// the two can't share one. The clock is only the master's, and the slave listens to its pad. For the data line core 1
// does what a wire would: it holds a third pad low while either of the two pulls its own pad low, and both listen to that.
#include <string.h>
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "driver/i2c_slave.h"
#include "esp_attr.h"
#include "esp_rom_gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "soc/gpio_sig_map.h"
#include "soc/gpio_struct.h"
#include "unity.h"
#include "unity_test_runner.h"

#define M_SDA 18
#define M_SCL 19
#define S_SDA 21
#define S_SCL 22
#define LINE 23

static volatile bool s_wire;
static SemaphoreHandle_t s_wire_gone;
static void IRAM_ATTR wire(void *arg)
{
    portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
    portENTER_CRITICAL(&mux);
    while (s_wire) {
        uint32_t in = GPIO.in;
        if (in >> M_SDA & in >> S_SDA & 1) GPIO.out_w1ts = 1 << LINE; else GPIO.out_w1tc = 1 << LINE;
    }
    portEXIT_CRITICAL(&mux);
    xSemaphoreGive(s_wire_gone);
    vTaskDelete(NULL);
}

static i2c_master_bus_handle_t s_bus;
static i2c_master_dev_handle_t s_dev;
static i2c_slave_dev_handle_t s_slave;
static QueueHandle_t s_got;

static bool IRAM_ATTR got(i2c_slave_dev_handle_t slave, const i2c_slave_rx_done_event_data_t *e, void *queue)
{
    BaseType_t woken = pdFALSE;
    xQueueSendFromISR(queue, e, &woken);
    return woken;
}

// IDF has two slave drivers, and builds one. What differs between them is here.
static uint8_t s_out[300], s_in[304];
#if CONFIG_I2C_ENABLE_SLAVE_DRIVER_VERSION_2
static size_t s_asked;
static uint8_t s_heard[304];
static bool IRAM_ATTR got_v2(i2c_slave_dev_handle_t slave, const i2c_slave_rx_done_event_data_t *e, void *queue)
{
    memcpy(s_heard, e->buffer, e->length <= sizeof(s_heard) ? e->length : sizeof(s_heard));
    return got(slave, e, queue);
}
#define ROOM .send_buf_depth = 512, .receive_buf_depth = 512
#define CALLBACK { .on_receive = got_v2 }
static void listen(size_t n) { s_asked = n; }
static void check_event(const i2c_slave_rx_done_event_data_t *e) { TEST_ASSERT_EQUAL(s_asked, e->length); memcpy(s_in, s_heard, s_asked); }
static void answer(const uint8_t *from, size_t n)
{
    uint32_t written;
    TEST_ESP_OK(i2c_slave_write(s_slave, from, n, &written, 500));
    TEST_ASSERT_EQUAL(n, written);
}
#else
#define ROOM .send_buf_depth = 512
#define CALLBACK { .on_recv_done = got }
static void listen(size_t n) { TEST_ESP_OK(i2c_slave_receive(s_slave, s_in, n)); }
static void check_event(const i2c_slave_rx_done_event_data_t *e) { TEST_ASSERT_EQUAL_PTR(s_in, e->buffer); }
static void answer(const uint8_t *from, size_t n) { TEST_ESP_OK(i2c_slave_transmit(s_slave, from, n, 500)); }
#endif

// The driver connects each port to its own pads: this moves the inputs to the shared ones.
static void rewire(void)
{
    esp_rom_gpio_connect_in_signal(LINE, I2CEXT0_SDA_IN_IDX, false);
    esp_rom_gpio_connect_in_signal(LINE, I2CEXT1_SDA_IN_IDX, false);
    esp_rom_gpio_connect_in_signal(M_SCL, I2CEXT1_SCL_IN_IDX, false);
}

static void up(uint32_t speed, i2c_addr_bit_len_t len, uint16_t address, size_t depth)
{
    gpio_config_t io = { .pin_bit_mask = 1 << LINE, .mode = GPIO_MODE_INPUT_OUTPUT };
    TEST_ESP_OK(gpio_config(&io));
    gpio_set_level(LINE, 1);
    i2c_master_bus_config_t mc = { .i2c_port = 0, .sda_io_num = M_SDA, .scl_io_num = M_SCL, .clk_source = I2C_CLK_SRC_DEFAULT,
                                   .glitch_ignore_cnt = 7, .trans_queue_depth = depth, .flags.enable_internal_pullup = true };
    TEST_ESP_OK(i2c_new_master_bus(&mc, &s_bus));
    i2c_device_config_t dc = { .dev_addr_length = len, .device_address = address, .scl_speed_hz = speed };
    TEST_ESP_OK(i2c_master_bus_add_device(s_bus, &dc, &s_dev));
    i2c_slave_config_t sc = { .i2c_port = 1, .sda_io_num = S_SDA, .scl_io_num = S_SCL, .clk_source = I2C_CLK_SRC_DEFAULT,
                              ROOM, .slave_addr = address, .addr_bit_len = len };
    TEST_ESP_OK(i2c_new_slave_device(&sc, &s_slave));
    gpio_pullup_en(S_SDA);
    gpio_pullup_en(S_SCL);
    s_got = xQueueCreate(4, sizeof(i2c_slave_rx_done_event_data_t));
    i2c_slave_event_callbacks_t cbs = CALLBACK;
    TEST_ESP_OK(i2c_slave_register_event_callbacks(s_slave, &cbs, s_got));
    rewire();
    s_wire = true;
    s_wire_gone = xSemaphoreCreateBinary();
    xTaskCreatePinnedToCore(wire, "wire", 2048, NULL, 20, NULL, 1);
    vTaskDelay(5);
}
static void down(void)
{
    s_wire = false;
    xSemaphoreTake(s_wire_gone, portMAX_DELAY);
    vSemaphoreDelete(s_wire_gone);
    TEST_ESP_OK(i2c_del_slave_device(s_slave));
    TEST_ESP_OK(i2c_master_bus_rm_device(s_dev));
    TEST_ESP_OK(i2c_del_master_bus(s_bus));
    vQueueDelete(s_got);
}

static void fill(int seed) { for (int i = 0; i < sizeof(s_out); i++) s_out[i] = i * 7 + seed; }
static void expect(size_t n)
{
    i2c_slave_rx_done_event_data_t e;
    TEST_ASSERT_EQUAL(pdTRUE, xQueueReceive(s_got, &e, pdMS_TO_TICKS(500)));
    check_event(&e);
    TEST_ASSERT_EQUAL_HEX8_ARRAY(s_out, s_in, n);
    for (int i = n; i < sizeof(s_in); i++) TEST_ASSERT_EQUAL_HEX8(0xEE, s_in[i]);
}
static void await(size_t n) { memset(s_in, 0xEE, sizeof(s_in)); listen(n); }

// Around each place where the 32-byte FIFO fills up: the address takes one of the first 32, or two.
static const int SIZES[] = { 1, 2, 15, 16, 17, 30, 31, 32, 33, 62, 63, 64, 65, 95, 96, 97, 200, 300 };
#define N (sizeof(SIZES) / sizeof(SIZES[0]))

TEST_CASE("master writes, slave hears", "[bus]")
{
    up(100000, I2C_ADDR_BIT_LEN_7, 0x58, 0);
    for (int i = 0; i < N; i++) {
        fill(i);
        await(SIZES[i]);
        TEST_ESP_OK(i2c_master_transmit(s_dev, s_out, SIZES[i], 500));
        expect(SIZES[i]);
    }
    down();
}

TEST_CASE("master writes from many buffers", "[bus]")
{
    up(100000, I2C_ADDR_BIT_LEN_7, 0x58, 0);
    fill(3);
    // 1, 0, 33, 31, 40 and 95 bytes: an empty one is passed over.
    i2c_master_transmit_multi_buffer_info_t parts[] = { { s_out, 1 }, { s_out, 0 }, { s_out + 1, 33 }, { s_out + 34, 31 }, { s_out + 65, 40 }, { s_out + 105, 95 } };
    await(200);
    TEST_ESP_OK(i2c_master_multi_buffer_transmit(s_dev, parts, 6, 500));
    expect(200);
    down();
}

TEST_CASE("master reads what the slave has", "[bus]")
{
    up(100000, I2C_ADDR_BIT_LEN_7, 0x58, 0);
    for (int i = 0; i < N; i++) {
        fill(100 + i);
        memset(s_in, 0xEE, sizeof(s_in));
        answer(s_out, SIZES[i]);
        vTaskDelay(2);
        TEST_ESP_OK(i2c_master_receive(s_dev, s_in, SIZES[i], 500));
        TEST_ASSERT_EQUAL_HEX8_ARRAY(s_out, s_in, SIZES[i]);
        for (int k = SIZES[i]; k < sizeof(s_in); k++) TEST_ASSERT_EQUAL_HEX8(0xEE, s_in[k]);
    }
    down();
}

TEST_CASE("master writes, starts again and reads", "[bus]")
{
    up(100000, I2C_ADDR_BIT_LEN_7, 0x58, 0);
    uint8_t reg = 0x5A;
    for (int i = 0; i < N; i++) {
        fill(50 + i);
        memset(s_in, 0xEE, sizeof(s_in));
        answer(s_out, SIZES[i]);
        vTaskDelay(2);
        TEST_ESP_OK(i2c_master_transmit_receive(s_dev, &reg, 1, s_in, SIZES[i], 500));
        TEST_ASSERT_EQUAL_HEX8_ARRAY(s_out, s_in, SIZES[i]);
        for (int k = SIZES[i]; k < sizeof(s_in); k++) TEST_ASSERT_EQUAL_HEX8(0xEE, s_in[k]);
    }
    down();
}

TEST_CASE("the user's own list of operations", "[bus]")
{
    up(100000, I2C_ADDR_BIT_LEN_7, I2C_DEVICE_ADDRESS_NOT_USED, 0);
    i2c_del_slave_device(s_slave);
    i2c_slave_config_t sc = { .i2c_port = 1, .sda_io_num = S_SDA, .scl_io_num = S_SCL, .clk_source = I2C_CLK_SRC_DEFAULT, ROOM, .slave_addr = 0x33 };
    TEST_ESP_OK(i2c_new_slave_device(&sc, &s_slave));
    gpio_pullup_en(S_SDA);
    rewire();
    i2c_slave_event_callbacks_t cbs = CALLBACK;
    TEST_ESP_OK(i2c_slave_register_event_callbacks(s_slave, &cbs, s_got));
    fill(9);
    uint8_t address = 0x33 << 1, reads = 0x33 << 1 | 1;
    i2c_operation_job_t w[] = { { .command = I2C_MASTER_CMD_START }, { .command = I2C_MASTER_CMD_WRITE, .write = { true, &address, 1 } },
                                { .command = I2C_MASTER_CMD_WRITE, .write = { true, s_out, 50 } }, { .command = I2C_MASTER_CMD_STOP } };
    await(50);
    TEST_ESP_OK(i2c_master_execute_defined_operations(s_dev, w, 4, 500));
    expect(50);
    answer(s_out, 40);
    memset(s_in, 0xEE, sizeof(s_in));
    vTaskDelay(2);
    i2c_operation_job_t r[] = { { .command = I2C_MASTER_CMD_START }, { .command = I2C_MASTER_CMD_WRITE, .write = { true, &reads, 1 } },
                                { .command = I2C_MASTER_CMD_READ, .read = { I2C_ACK_VAL, s_in, 39 } }, { .command = I2C_MASTER_CMD_READ, .read = { I2C_NACK_VAL, s_in + 39, 1 } },
                                { .command = I2C_MASTER_CMD_STOP } };
    TEST_ESP_OK(i2c_master_execute_defined_operations(s_dev, r, 5, 500));
    TEST_ASSERT_EQUAL_HEX8_ARRAY(s_out, s_in, 40);
    // Refused before anything goes out.
    r[3].read.ack_value = I2C_ACK_VAL;
    TEST_ESP_ERR(ESP_ERR_INVALID_ARG, i2c_master_execute_defined_operations(s_dev, r, 5, 500));
    r[0].command = 9;
    TEST_ESP_ERR(ESP_ERR_INVALID_ARG, i2c_master_execute_defined_operations(s_dev, r, 5, 500));
    TEST_ESP_ERR(ESP_ERR_INVALID_ARG, i2c_master_execute_defined_operations(s_dev, r, 17, 500));
    down();
}

TEST_CASE("ten-bit addresses", "[bus]")
{
    up(100000, I2C_ADDR_BIT_LEN_10, 0x234, 0);
    for (int i = 0; i < N; i++) {
        fill(i + 30);
        await(SIZES[i]);
        TEST_ESP_OK(i2c_master_transmit(s_dev, s_out, SIZES[i], 500));
        expect(SIZES[i]);
    }
    down();
}

TEST_CASE("probe finds the slave, and no other", "[bus]")
{
    up(100000, I2C_ADDR_BIT_LEN_7, 0x58, 0);
    TEST_ESP_OK(i2c_master_probe(s_bus, 0x58, 100));
    TEST_ESP_ERR(ESP_ERR_NOT_FOUND, i2c_master_probe(s_bus, 0x59, 100));
    rewire();
    TEST_ESP_OK(i2c_master_probe(s_bus, 0x58, 100));
    down();
}

static volatile int s_done;
static bool IRAM_ATTR done(i2c_master_dev_handle_t dev, const i2c_master_event_data_t *e, void *arg) { if (e->event == I2C_EVENT_DONE) s_done++; return false; }

TEST_CASE("queued writes and reads arrive in order", "[bus]")
{
    up(400000, I2C_ADDR_BIT_LEN_7, 0x58, 8);
    i2c_master_event_callbacks_t cbs = { .on_trans_done = done };
    TEST_ESP_OK(i2c_master_register_event_callbacks(s_dev, &cbs, NULL));
    for (int i = 0; i < N; i++) {
        s_done = 0;
        fill(i);
        await(SIZES[i]);
        TEST_ESP_OK(i2c_master_transmit(s_dev, s_out, SIZES[i], -1));
        expect(SIZES[i]);
        vTaskDelay(2);
        TEST_ASSERT_EQUAL(1, s_done);
    }
    // Eight at once. The first is long, so that the others are all in the queue before the bus is idle: C loses one that
    // is queued just as that happens, and then waits for it in vain.
    fill(77);
    s_done = 0;
    for (int i = 0; i < 8; i++) TEST_ESP_OK(i2c_master_transmit(s_dev, s_out + i, i ? 40 : 290, -1));
    TEST_ESP_OK(i2c_master_bus_wait_all_done(s_bus, 1000));
    vTaskDelay(20);
    TEST_ASSERT_EQUAL(8, s_done);
    // Reads, to three buffers.
    answer(s_out, 260);
    memset(s_in, 0xEE, sizeof(s_in));
    vTaskDelay(2);
    TEST_ESP_OK(i2c_master_receive(s_dev, s_in, 180, -1));
    TEST_ESP_OK(i2c_master_receive(s_dev, s_in + 180, 40, -1));
    TEST_ESP_OK(i2c_master_receive(s_dev, s_in + 220, 40, -1));
    TEST_ESP_OK(i2c_master_bus_wait_all_done(s_bus, 1000));
    vTaskDelay(20);
    TEST_ASSERT_EQUAL_HEX8_ARRAY(s_out, s_in, 260);
    down();
}

TEST_CASE("bad arguments", "[bus]")
{
    i2c_master_bus_handle_t b;
    i2c_master_bus_config_t c = { .i2c_port = 2, .sda_io_num = M_SDA, .scl_io_num = M_SCL, .clk_source = I2C_CLK_SRC_DEFAULT, .flags.enable_internal_pullup = true };
    TEST_ESP_ERR(ESP_ERR_INVALID_ARG, i2c_new_master_bus(&c, &b));
    c.i2c_port = 0; c.sda_io_num = 24;
    TEST_ESP_ERR(ESP_ERR_INVALID_ARG, i2c_new_master_bus(&c, &b));
    c.sda_io_num = M_SDA; c.flags.allow_pd = true;
    TEST_ESP_ERR(ESP_ERR_NOT_SUPPORTED, i2c_new_master_bus(&c, &b));
    c.flags.allow_pd = false;
    TEST_ESP_OK(i2c_new_master_bus(&c, &b));
    i2c_device_config_t dc = { .device_address = 0x58 };
    i2c_master_dev_handle_t d;
    TEST_ESP_ERR(ESP_ERR_INVALID_ARG, i2c_master_bus_add_device(b, &dc, &d));
    dc.scl_speed_hz = 100000;
    TEST_ESP_OK(i2c_master_bus_add_device(b, &dc, &d));
    uint8_t x;
    TEST_ESP_ERR(ESP_ERR_INVALID_ARG, i2c_master_transmit(d, NULL, 1, 10));
    TEST_ESP_ERR(ESP_ERR_INVALID_ARG, i2c_master_transmit(d, &x, 0, 10));
    TEST_ESP_ERR(ESP_ERR_INVALID_ARG, i2c_master_receive(d, &x, 0, 10));
    TEST_ESP_ERR(ESP_ERR_INVALID_ARG, i2c_master_transmit_receive(d, &x, 1, NULL, 1, 10));
    TEST_ESP_ERR(ESP_ERR_INVALID_ARG, i2c_master_probe(NULL, 1, 10));
    i2c_master_event_callbacks_t cbs = { 0 };
    TEST_ESP_ERR(ESP_ERR_INVALID_STATE, i2c_master_register_event_callbacks(d, &cbs, NULL));
    TEST_ESP_OK(i2c_master_bus_wait_all_done(b, 10));
    TEST_ESP_OK(i2c_master_bus_reset(b));
    TEST_ESP_OK(i2c_master_bus_rm_device(d));
    TEST_ESP_OK(i2c_del_master_bus(b));
    TEST_ESP_ERR(ESP_ERR_INVALID_ARG, i2c_master_bus_rm_device(NULL));
}

void app_main(void) { unity_run_menu(); }
