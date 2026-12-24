// What IDF's own tests of the RMT driver never reach: the simple encoder, where each encoder stops and goes on, the symbols
// that really go out when the memory is filled in halves, and what the interrupt costs. gcc's build of IDF's C passes every
// case: a case says what the C does, right or wrong.
#include <string.h>
#include "driver/gpio.h"
#include "driver/rmt_rx.h"
#include "driver/rmt_tx.h"
#include "esp_attr.h"
#include "esp_cpu.h"
#include "esp_heap_caps.h"
#include "esp_random.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "rmt_private.h"
#include "unity.h"

#define MEMORY 64
#define GUARD 0xA5A5A5A5

// ---- encoders, on a channel in ordinary memory ----
static rmt_tx_channel_t *s_channel;
static uint32_t *s_memory;
static uint32_t s_sent[4096];
static size_t s_count;
static uint32_t s_seed;
static uint32_t rnd(uint32_t below) { s_seed = s_seed * 1103515245 + 12345; return (s_seed >> 8) % below; }

static void channel_up(void)
{
    s_channel = calloc(1, sizeof(rmt_tx_channel_t));
    s_memory = malloc(4 * (MEMORY + 2));
    s_channel->base.hw_mem_base = (rmt_symbol_word_t *)s_memory + 1;
    s_channel->ping_pong_symbols = MEMORY / 2;
    s_count = 0;
}
static void channel_down(void) { free(s_channel); free(s_memory); }

// One call, with `room` symbols free at the channel's place. Takes the symbols out and checks nothing else was written.
static rmt_encode_state_t encode(rmt_encoder_handle_t e, const void *data, size_t bytes, size_t room, size_t *wrote)
{
    rmt_encode_state_t state = 0x55;
    for (int i = 0; i < MEMORY + 2; i++) s_memory[i] = GUARD;
    size_t at = s_channel->mem_off;
    s_channel->mem_end = at + room;
    size_t n = e->encode(e, &s_channel->base, data, bytes, &state);
    TEST_ASSERT_LESS_OR_EQUAL(room, n);
    for (int i = 0; i < MEMORY + 2; i++) {
        bool ours = i >= at + 1 && i < at + 1 + n;
        if (ours) { TEST_ASSERT_LESS_THAN(4096, s_count); s_sent[s_count++] = s_memory[i]; }
        else TEST_ASSERT_EQUAL_HEX32(GUARD, s_memory[i]);
    }
    TEST_ASSERT_EQUAL(at + n >= MEMORY ? 0 : at + n, s_channel->mem_off);
    if (wrote) *wrote = n;
    return state;
}
static size_t random_room(void) { size_t most = MEMORY - s_channel->mem_off; return rnd(4) == 0 ? most : 1 + rnd(most); }

static const rmt_symbol_word_t ZERO = { .level0 = 1, .duration0 = 3, .duration1 = 9 }, ONE = { .level0 = 1, .duration0 = 9, .duration1 = 3 };

TEST_CASE("bytes encoder stops anywhere and goes on", "[encoder]")
{
    s_seed = 1;
    channel_up();
    uint8_t data[64];
    for (int round = 0; round < 400; round++) {
        bool msb = rnd(2);
        rmt_bytes_encoder_config_t c = { .bit0 = ZERO, .bit1 = ONE, .flags.msb_first = !msb }, right = { .bit0 = ONE, .bit1 = ZERO, .flags.msb_first = msb };
        rmt_encoder_handle_t e;
        TEST_ESP_OK(rmt_new_bytes_encoder(&c, &e));
        TEST_ESP_OK(rmt_bytes_encoder_update_config(e, &right));
        for (int again = 0; again < 2; again++) {
            size_t bytes = 1 + rnd(sizeof(data)), wrote;
            for (int i = 0; i < bytes; i++) data[i] = rnd(256);
            s_count = 0;
            for (;;) {
                size_t room = random_room(), left = bytes * 8 - s_count;
                rmt_encode_state_t s = encode(e, data, bytes, room, &wrote);
                TEST_ASSERT_EQUAL(left < room ? left : room, wrote);
                TEST_ASSERT_EQUAL((left <= room ? RMT_ENCODING_COMPLETE : 0) | (left >= room ? RMT_ENCODING_MEM_FULL : 0), s);
                if (s & RMT_ENCODING_COMPLETE) break;
            }
            for (int i = 0; i < bytes * 8; i++) {
                bool bit = data[i / 8] >> (msb ? 7 - i % 8 : i % 8) & 1;
                TEST_ASSERT_EQUAL_HEX32(bit ? ZERO.val : ONE.val, s_sent[i]);
            }
        }
        // A reset in the middle starts again from the first bit.
        if (s_channel->mem_off <= MEMORY - 5) {
            s_count = 0;
            TEST_ASSERT_EQUAL(RMT_ENCODING_MEM_FULL, encode(e, data, 8, 3, NULL));
            TEST_ESP_OK(rmt_encoder_reset(e));
            encode(e, data, 8, 2, NULL);
            TEST_ASSERT_EQUAL_HEX32(s_sent[0], s_sent[3]);
            TEST_ASSERT_EQUAL_HEX32(s_sent[1], s_sent[4]);
        }
        TEST_ESP_OK(rmt_del_encoder(e));
    }
    channel_down();
}

TEST_CASE("copy encoder stops anywhere and goes on", "[encoder]")
{
    s_seed = 2;
    channel_up();
    static uint32_t data[256];
    for (int i = 0; i < 256; i++) data[i] = 0x10001 * i + 7;
    rmt_copy_encoder_config_t c = {};
    rmt_encoder_handle_t e;
    TEST_ESP_OK(rmt_new_copy_encoder(&c, &e));
    for (int round = 0; round < 400; round++) {
        size_t n = 1 + rnd(256), wrote;
        s_count = 0;
        for (;;) {
            size_t room = random_room(), left = n - s_count;
            // The bytes past the last whole symbol are dropped.
            rmt_encode_state_t s = encode(e, data, n * 4 + rnd(4), room, &wrote);
            TEST_ASSERT_EQUAL(left < room ? left : room, wrote);
            TEST_ASSERT_EQUAL((left <= room ? RMT_ENCODING_COMPLETE : 0) | (left >= room ? RMT_ENCODING_MEM_FULL : 0), s);
            if (s & RMT_ENCODING_COMPLETE) break;
        }
        TEST_ASSERT_EQUAL_HEX32_ARRAY(data, s_sent, n);
    }
    TEST_ESP_OK(rmt_del_encoder(e));
    channel_down();
}

// A callback that writes `chunk` symbols at a time or refuses, `total` in all. It says it is done with its last symbols, or
// in a call of its own when `late`.
typedef struct { size_t chunk, total; bool late, stuck; int calls; } source_t;
static size_t IRAM_ATTR source(const void *data, size_t bytes, size_t written, size_t room, rmt_symbol_word_t *to, bool *done, void *arg)
{
    source_t *s = arg;
    s->calls++;
    if (s->stuck) return 0;
    size_t left = s->total - written, n = left < s->chunk ? left : s->chunk;
    if (s->late && left == 0) { *done = true; return 0; }
    if (room < n) return 0;
    for (size_t i = 0; i < n; i++) to[i].val = 0x20000 * (written + i + 1) + bytes + *(const uint8_t *)data;
    if (!s->late && n == left) *done = true;
    return n;
}

TEST_CASE("simple encoder fills the room exactly", "[encoder]")
{
    s_seed = 3;
    channel_up();
    int lost_ends = 0;
    for (int round = 0; round < 600; round++) {
        source_t s = { .chunk = 1 + rnd(20), .late = rnd(2) };
        s.total = 1 + rnd(300);
        rmt_simple_encoder_config_t c = { .callback = source, .arg = &s, .min_chunk_size = rnd(2) ? 20 : 0 };
        rmt_encoder_handle_t e;
        TEST_ESP_OK(rmt_new_simple_encoder(&c, &e));
        uint8_t data = 5;
        s_count = 0;
        for (;;) {
            size_t room = random_room(), wrote;
            rmt_encode_state_t st = encode(e, &data, 9, room, &wrote);
            if (st == RMT_ENCODING_COMPLETE) break;
            TEST_ASSERT_EQUAL(RMT_ENCODING_MEM_FULL, st);
            TEST_ASSERT_EQUAL(room, wrote);
        }
        // C forgets what is left in its own buffer when the callback ended there and the room ran out first.
        TEST_ASSERT_LESS_OR_EQUAL(s.total, s_count);
        if (s_count < s.total) { TEST_ASSERT_FALSE(s.late); TEST_ASSERT_LESS_THAN(s.chunk, s.total - s_count); lost_ends++; }
        for (int i = 0; i < s_count; i++) TEST_ASSERT_EQUAL_HEX32(0x20000 * (i + 1) + 14, s_sent[i]);
        // Without a reset the next transmission is that forgotten end and nothing else.
        if (s_count < s.total) {
            size_t rest = s.total - s_count;
            while (s_count < s.total) encode(e, &data, 9, MEMORY - s_channel->mem_off, NULL);
            for (int i = s.total - rest; i < s.total; i++) TEST_ASSERT_EQUAL_HEX32(0x20000 * (i + 1) + 14, s_sent[i]);
        }
        TEST_ESP_OK(rmt_encoder_reset(e));
        s_count = 0;
        while (encode(e, &data, 9, MEMORY - s_channel->mem_off, NULL) != RMT_ENCODING_COMPLETE) {}
        TEST_ASSERT_EQUAL_HEX32(0x20000 + 14, s_sent[0]);
        TEST_ESP_OK(rmt_del_encoder(e));
    }
    printf("%d of 600 lost their end\n", lost_ends);
    TEST_ASSERT_EQUAL(51, lost_ends);
    channel_down();
}

TEST_CASE("simple encoder gives up on a callback that refuses its own buffer", "[encoder]")
{
    channel_up();
    source_t s = { .stuck = true };
    rmt_simple_encoder_config_t c = { .callback = source, .arg = &s, .min_chunk_size = 8 };
    rmt_encoder_handle_t e;
    TEST_ESP_OK(rmt_new_simple_encoder(&c, &e));
    size_t wrote;
    TEST_ASSERT_EQUAL(RMT_ENCODING_COMPLETE, encode(e, "x", 1, 10, &wrote));
    TEST_ASSERT_EQUAL(0, wrote);
    TEST_ASSERT_EQUAL(2, s.calls);
    TEST_ESP_OK(rmt_del_encoder(e));
    channel_down();
}

TEST_CASE("encoders refuse null", "[encoder]")
{
    rmt_encoder_handle_t e;
    rmt_bytes_encoder_config_t b = {};
    rmt_copy_encoder_config_t c = {};
    rmt_simple_encoder_config_t s = {};
    TEST_ESP_ERR(ESP_ERR_INVALID_ARG, rmt_new_bytes_encoder(NULL, &e));
    TEST_ESP_ERR(ESP_ERR_INVALID_ARG, rmt_new_bytes_encoder(&b, NULL));
    TEST_ESP_ERR(ESP_ERR_INVALID_ARG, rmt_bytes_encoder_update_config(NULL, &b));
    TEST_ESP_ERR(ESP_ERR_INVALID_ARG, rmt_new_copy_encoder(NULL, &e));
    TEST_ESP_ERR(ESP_ERR_INVALID_ARG, rmt_new_copy_encoder(&c, NULL));
    TEST_ESP_ERR(ESP_ERR_INVALID_ARG, rmt_new_simple_encoder(NULL, &e));
    TEST_ESP_ERR(ESP_ERR_INVALID_ARG, rmt_new_simple_encoder(&s, NULL));
    TEST_ESP_ERR(ESP_ERR_INVALID_ARG, rmt_del_encoder(NULL));
    TEST_ESP_ERR(ESP_ERR_INVALID_ARG, rmt_encoder_reset(NULL));
    uint32_t *zeros = rmt_alloc_encoder_mem(64);
    for (int i = 0; i < 16; i++) TEST_ASSERT_EQUAL(0, zeros[i]);
    free(zeros);
}

// ---- on the wire: a transmitter with 64 symbols of memory, heard by a receiver with the other 448 ----
#define PIN 18
static rmt_symbol_word_t s_heard[448];
static size_t s_heard_count;
static bool IRAM_ATTR heard(rmt_channel_handle_t rx, const rmt_rx_done_event_data_t *e, void *task)
{
    BaseType_t woken = pdFALSE;
    s_heard_count = e->num_symbols;
    vTaskNotifyGiveFromISR(task, &woken);
    return woken;
}

static void on_the_wire(rmt_encoder_handle_t e, const void *data, size_t bytes, const uint32_t *want, size_t n, bool eot)
{
    rmt_channel_handle_t tx, rx;
    // The receiver first: its pad setup would take the transmitter's signal off the pin.
    rmt_rx_channel_config_t rc = { .gpio_num = PIN, .clk_src = RMT_CLK_SRC_DEFAULT, .resolution_hz = 10000000, .mem_block_symbols = 448 };
    TEST_ESP_OK(rmt_new_rx_channel(&rc, &rx));
    rmt_tx_channel_config_t tc = { .gpio_num = PIN, .clk_src = RMT_CLK_SRC_DEFAULT, .resolution_hz = 10000000, .mem_block_symbols = 64,
                                   .trans_queue_depth = 2, .flags.io_loop_back = true };
    TEST_ESP_OK(rmt_new_tx_channel(&tc, &tx));
    rmt_rx_event_callbacks_t cbs = { .on_recv_done = heard };
    TEST_ESP_OK(rmt_rx_register_event_callbacks(rx, &cbs, xTaskGetCurrentTaskHandle()));
    TEST_ESP_OK(rmt_enable(tx));
    TEST_ESP_OK(rmt_enable(rx));
    rmt_receive_config_t r = { .signal_range_min_ns = 100, .signal_range_max_ns = 100000 };
    TEST_ESP_OK(rmt_receive(rx, s_heard, sizeof(s_heard), &r));
    rmt_transmit_config_t t = { .flags.eot_level = eot };
    TEST_ESP_OK(rmt_transmit(tx, e, data, bytes, &t));
    TEST_ASSERT_NOT_EQUAL(0, ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(500)));
    TEST_ESP_OK(rmt_tx_wait_all_done(tx, 500));
    TEST_ASSERT_EQUAL(eot, gpio_get_level(PIN));
    TEST_ASSERT_EQUAL(n, s_heard_count);
    for (int i = 0; i < n; i++) {
        rmt_symbol_word_t w = { .val = want[i] };
        TEST_ASSERT_EQUAL(w.level0, s_heard[i].level0);
        TEST_ASSERT_INT_WITHIN(1, w.duration0, s_heard[i].duration0);
        // The last level goes on into the line's rest.
        if (i < n - 1) TEST_ASSERT_INT_WITHIN(1, w.duration1, s_heard[i].duration1);
    }
    TEST_ESP_OK(rmt_disable(tx)); TEST_ESP_OK(rmt_disable(rx));
    TEST_ESP_OK(rmt_del_channel(tx)); TEST_ESP_OK(rmt_del_channel(rx));
}

static uint32_t s_want[448];
static size_t IRAM_ATTR wave(const void *data, size_t bytes, size_t written, size_t room, rmt_symbol_word_t *to, bool *done, void *arg)
{
    // Seven at a time, so that the halves of the memory never end on one of its calls.
    if (room < 7) return 0;
    for (int i = 0; i < 7; i++) to[i].val = s_want[written + i];
    if (written + 7 == *(size_t *)arg) *done = true;
    return 7;
}

TEST_CASE("the symbols that go out, by each encoder", "[wire]")
{
    s_seed = 4;
    for (int i = 0; i < 448; i++) s_want[i] = ((rmt_symbol_word_t) { .level0 = 1, .duration0 = 20 + rnd(40), .level1 = 0, .duration1 = 20 + rnd(40) }).val;
    rmt_encoder_handle_t e;
    rmt_copy_encoder_config_t cc = {};
    TEST_ESP_OK(rmt_new_copy_encoder(&cc, &e));
    // Around each place where a half of the memory ends.
    const size_t sizes[] = { 1, 31, 32, 33, 63, 64, 65, 95, 96, 97, 127, 128, 129, 300, 440 };
    for (int i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++) on_the_wire(e, s_want, 4 * sizes[i], s_want, sizes[i], false);
    TEST_ESP_OK(rmt_del_encoder(e));

    size_t total = 413;
    rmt_simple_encoder_config_t sc = { .callback = wave, .arg = &total, .min_chunk_size = 7 };
    TEST_ESP_OK(rmt_new_simple_encoder(&sc, &e));
    on_the_wire(e, "x", 1, s_want, total, false);
    TEST_ESP_OK(rmt_del_encoder(e));

    uint8_t bytes[50];
    static uint32_t bits[400];
    for (int i = 0; i < 50; i++) bytes[i] = rnd(256);
    rmt_bytes_encoder_config_t bc = { .bit0 = { .level0 = 1, .duration0 = 10, .duration1 = 30 }, .bit1 = { .level0 = 1, .duration0 = 30, .duration1 = 10 }, .flags.msb_first = true };
    for (int i = 0; i < 400; i++) bits[i] = bytes[i / 8] >> (7 - i % 8) & 1 ? bc.bit1.val : bc.bit0.val;
    TEST_ESP_OK(rmt_new_bytes_encoder(&bc, &e));
    on_the_wire(e, bytes, 50, bits, 400, false);
    TEST_ESP_OK(rmt_del_encoder(e));
}

// ---- what the interrupt costs: a task that does nothing but read the clock, on the core that takes it ----
#define GAPS 512
static uint32_t s_gaps[GAPS];
static volatile bool s_running;
static bool IRAM_ATTR ended(rmt_channel_handle_t tx, const rmt_tx_done_event_data_t *e, void *arg) { s_running = false; return false; }
static int IRAM_ATTR NOINLINE_ATTR watch(void)
{
    int n = 0;
    uint32_t last = esp_cpu_get_cycle_count();
    while (s_running) {
        uint32_t now = esp_cpu_get_cycle_count();
        if (now - last > 100 && n < GAPS) s_gaps[n++] = now - last;
        last = now;
    }
    return n;
}
static int by_size(const void *a, const void *b) { return *(const uint32_t *)a > *(const uint32_t *)b ? 1 : -1; }

TEST_CASE("cycles of the transmit interrupt", "[wire]")
{
    static uint8_t leds[300];
    for (int i = 0; i < 300; i++) leds[i] = i * 37;
    rmt_channel_handle_t tx;
    rmt_tx_channel_config_t tc = { .gpio_num = PIN, .clk_src = RMT_CLK_SRC_DEFAULT, .resolution_hz = 10000000, .mem_block_symbols = 64, .trans_queue_depth = 1 };
    TEST_ESP_OK(rmt_new_tx_channel(&tc, &tx));
    rmt_tx_event_callbacks_t cbs = { .on_trans_done = ended };
    TEST_ESP_OK(rmt_tx_register_event_callbacks(tx, &cbs, NULL));
    TEST_ESP_OK(rmt_enable(tx));
    rmt_encoder_handle_t e;
    rmt_bytes_encoder_config_t bc = { .bit0 = ZERO, .bit1 = ONE, .flags.msb_first = true };
    TEST_ESP_OK(rmt_new_bytes_encoder(&bc, &e));
    rmt_transmit_config_t t = {};
    uint32_t first = UINT32_MAX;
    int n = 0;
    for (int round = 0; round < 5; round++) {
        s_running = true;
        uint32_t from = esp_cpu_get_cycle_count();
        TEST_ESP_OK(rmt_transmit(tx, e, leds, sizeof(leds), &t));
        uint32_t took = esp_cpu_get_cycle_count() - from;
        if (took < first) first = took;
        n = watch();
        TEST_ESP_OK(rmt_tx_wait_all_done(tx, 100));
    }
    // 2400 symbols, 64 at the start and 32 a time: 73 refills, and the end twice.
    qsort(s_gaps, n, 4, by_size);
    printf("RMTBENCH rmt_transmit %lu, interrupt %lu at best, %lu median, %lu at most, of %d\n", first, s_gaps[0], s_gaps[n / 2], s_gaps[n - 1], n);
    TEST_ASSERT_GREATER_THAN(72, n);
    TEST_ESP_OK(rmt_del_encoder(e));
    TEST_ESP_OK(rmt_disable(tx));
    TEST_ESP_OK(rmt_del_channel(tx));
}
