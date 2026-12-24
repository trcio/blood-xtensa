// What IDF's own tests of esp_event, esp_system's services and the interrupt allocator never reach. gcc's build of IDF's C passes
// every case: a case says what the C does, right or wrong.
//
// Two cases make thousands of calls from a fixed sequence of random numbers and sum up every answer. The sum they expect is the
// one gcc's build of the C gives.
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "esp_attr.h"
#include "esp_cpu.h"
#include "esp_event.h"
#include "esp_event_private.h"
#include "esp_freertos_hooks.h"
#include "esp_heap_caps.h"
#include "esp_intr_alloc.h"
#include "esp_ipc.h"
#include "esp_log.h"
#include "esp_private/crosscore_int.h"
#include "esp_private/esp_ipc.h"
#include "esp_private/esp_task_wdt.h"
#include "esp_task_wdt.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "soc/dport_reg.h"
#include "soc/interrupts.h"
#include "unity.h"
#include "xt_utils.h"

// The ROM's header declares them, with much else.
void ets_isr_mask(uint32_t mask);
void ets_isr_unmask(uint32_t mask);

void app_main(void)
{
    unity_run_menu();
}

#define EVENTS_BY_INSTANCE 0xb1d91735
#define EVENTS_BY_FUNCTION 0xc6c2b9bf
#if CONFIG_FREERTOS_UNICORE
#define EVENTS_LOST 300
#define INTERRUPTS 0xd0db3531
#else
#define EVENTS_LOST (CONFIG_ESP_EVENT_LOOP_PROFILING ? 308 : 292)
#define INTERRUPTS 0x474646a5
#endif
#ifndef CONFIG_ESP_EVENT_LOOP_PROFILING
#define CONFIG_ESP_EVENT_LOOP_PROFILING 0
#endif

// ---- a sequence of numbers, and a sum of answers ----

static uint32_t s_random, s_sum;

static uint32_t pick(uint32_t n)
{
    s_random = s_random * 1664525 + 1013904223;
    return (s_random >> 8) % n;
}

static void sum(uint32_t v)
{
    for (int i = 0; i < 4; i++, v >>= 8) {
        s_sum = (s_sum ^ (v & 0xff)) * 16777619;
    }
}

static void sum_text(const char *s)
{
    while (*s) {
        s_sum = (s_sum ^ (uint8_t)*s++) * 16777619;
    }
}

static void start_sum(uint32_t seed)
{
    s_random = seed;
    s_sum = 2166136261u;
}

// ---- esp_event ----

ESP_EVENT_DEFINE_BASE(BASE_A);
ESP_EVENT_DEFINE_BASE(BASE_B);
ESP_EVENT_DEFINE_BASE(BASE_C);

static esp_event_loop_handle_t s_loop;
static esp_event_handler_instance_t s_instances[16];
static struct { esp_event_base_t base; int32_t id; } s_wanted[16];
static int s_depth, s_added;
// Handlers add handlers, so without an end to it they would fill the heap. After this many the loop starts anew.
#define MOST_ADDED 40
// Unregistering by function takes instances too, and then nobody may use them again: a sequence does the one or the other.
static bool s_by_function;

static esp_event_base_t any_base(void)
{
    uint32_t n = pick(8);
    return n < 3 ? BASE_A : n < 5 ? BASE_B : n < 6 ? BASE_C : ESP_EVENT_ANY_BASE;
}

static int32_t any_id(void)
{
    uint32_t n = pick(6);
    return n < 4 ? (int32_t)n : ESP_EVENT_ANY_ID;
}

static void event_step(void);

static void seen(int which, void *arg, esp_event_base_t base, int32_t id, void *data)
{
    sum(which);
    sum((uint32_t)arg);
    sum(base == BASE_A ? 1 : base == BASE_B ? 2 : base == BASE_C ? 3 : 4);
    sum(id);
    // The clean-up post reaches the handlers of every event too, with pointers for data.
    if (base == BASE_A || base == BASE_B || base == BASE_C) {
        sum(data ? *(uint8_t *)data : 0x100);
    }
    if (s_depth == 0 && pick(5) == 0) {
        s_depth++;
        event_step();
        s_depth--;
    }
}

static void handler_0(void *arg, esp_event_base_t base, int32_t id, void *data) { seen(0, arg, base, id, data); }
static void handler_1(void *arg, esp_event_base_t base, int32_t id, void *data) { seen(1, arg, base, id, data); }
static void handler_2(void *arg, esp_event_base_t base, int32_t id, void *data) { seen(2, arg, base, id, data); }
static const esp_event_handler_t s_handlers[] = {handler_0, handler_1, handler_2};

static void event_step(void)
{
    esp_event_base_t base = any_base();
    int32_t id = any_id();
    int n;
    switch (pick(8)) {
    case 0:
    case 1:
        if (++s_added > MOST_ADDED) {
            break;
        }
        sum(esp_event_handler_register_with(s_loop, base, id, s_handlers[pick(3)], (void *)pick(100)));
        break;
    case 2:
        n = pick(16);
        if (!s_instances[n] && ++s_added <= MOST_ADDED) {
            s_wanted[n].base = base;
            s_wanted[n].id = id;
            sum(esp_event_handler_instance_register_with(s_loop, base, id, s_handlers[pick(3)], (void *)(pick(100) + 1000),
                                                          s_by_function ? NULL : &s_instances[n]));
        }
        break;
    case 3:
        n = pick(16);
        if (s_instances[n]) {
            // Now and then under another base or id than it has.
            bool right = pick(6) != 0;
            esp_err_t e = esp_event_handler_instance_unregister_with(s_loop, right ? s_wanted[n].base : base, right ? s_wanted[n].id : id, s_instances[n]);
            sum(e);
            if (e == ESP_OK) {
                s_instances[n] = NULL;
            }
        }
        break;
    case 4:
        if (s_by_function) {
            sum(esp_event_handler_unregister_with(s_loop, base, id, s_handlers[pick(3)]));
        }
        break;
    default: {
        uint8_t data[40];
        size_t bytes = pick(41);
        memset(data, pick(256), sizeof(data));
        sum(esp_event_post_to(s_loop, base, id, pick(5) ? data : NULL, bytes, 0));
        break;
    }
    }
}

static uint32_t event_sequence(uint32_t seed, bool by_function)
{
    esp_event_loop_args_t args = {.queue_size = 6, .task_name = NULL};
    s_by_function = by_function;
    s_added = MOST_ADDED;
    s_loop = NULL;
    start_sum(seed);
    for (int i = 0; i < 1500; i++) {
        if (s_added >= MOST_ADDED) {
            if (s_loop) {
                TEST_ESP_OK(esp_event_loop_delete(s_loop));
            }
            TEST_ESP_OK(esp_event_loop_create(&args, &s_loop));
            memset(s_instances, 0, sizeof(s_instances));
            s_added = 0;
        }
        event_step();
        if (pick(3) == 0) {
            sum(esp_event_loop_run(s_loop, 0));
        }
        esp_event_base_t base = any_base();
        int32_t id = any_id();
        for (int h = 0; h < 3; h++) {
            sum(esp_event_is_handler_registered(s_loop, base, id, s_handlers[h]));
        }
    }
    TEST_ESP_OK(esp_event_loop_delete(s_loop));
    return s_sum;
}

TEST_CASE("events: random calls answer as in C", "[more]")
{
    // Its thousands of refusals and warnings.
    esp_log_level_set("event", ESP_LOG_NONE);
    size_t before = heap_caps_get_free_size(MALLOC_CAP_8BIT);
    uint32_t by_instance = 0, by_function = 0;
    for (int seed = 1; seed <= 8; seed++) {
        by_instance = by_instance * 31 + event_sequence(seed, false);
    }
    TEST_ASSERT_EQUAL(before, heap_caps_get_free_size(MALLOC_CAP_8BIT));
    for (int seed = 101; seed <= 108; seed++) {
        by_function = by_function * 31 + event_sequence(seed, true);
    }
    // C loses the copy of a request to unregister when a handler makes it and the queue is full.
    int lost = before - heap_caps_get_free_size(MALLOC_CAP_8BIT);
    esp_log_level_set("event", ESP_LOG_INFO);
    printf("events: 0x%08" PRIx32 " 0x%08" PRIx32 ", %d bytes lost\n", by_instance, by_function, lost);
    TEST_ASSERT_EQUAL(EVENTS_LOST, lost);
    TEST_ASSERT_EQUAL_HEX32(EVENTS_BY_INSTANCE, by_instance);
    TEST_ASSERT_EQUAL_HEX32(EVENTS_BY_FUNCTION, by_function);
}

TEST_CASE("events: refusals", "[more]")
{
    esp_event_loop_args_t args = {.queue_size = 1, .task_name = NULL};
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, esp_event_loop_create(NULL, &s_loop));
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, esp_event_loop_create(&args, NULL));
    args.queue_size = 1000000;
    TEST_ASSERT_EQUAL(ESP_ERR_NO_MEM, esp_event_loop_create(&args, &s_loop));
    args.queue_size = 1;
    args.task_name = "loop";
    args.task_stack_size = 10000000;
    TEST_ASSERT_EQUAL(ESP_FAIL, esp_event_loop_create(&args, &s_loop));
    args.task_name = NULL;
    TEST_ESP_OK(esp_event_loop_create(&args, &s_loop));
    TEST_ASSERT_EQUAL(ESP_ERR_NOT_FOUND, esp_event_handler_unregister_with(s_loop, BASE_A, 1, handler_0));
    TEST_ASSERT_EQUAL(ESP_ERR_NO_MEM, esp_event_post_to(s_loop, BASE_A, 1, handler_0, 10000000, 0));
    TEST_ESP_OK(esp_event_post_to(s_loop, BASE_A, 1, NULL, 0, 0));
    TEST_ASSERT_EQUAL(ESP_ERR_TIMEOUT, esp_event_post_to(s_loop, BASE_A, 1, "ab", 2, 1));
    TEST_ESP_OK(esp_event_loop_delete(s_loop));

    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_STATE, esp_event_loop_delete_default());
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_STATE, esp_event_post(BASE_A, 1, NULL, 0, 0));
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_STATE, esp_event_handler_unregister(BASE_A, 1, handler_0));
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_STATE, esp_event_handler_instance_unregister(BASE_A, 1, NULL));
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_STATE, esp_event_handler_instance_register(BASE_A, 1, handler_0, NULL, NULL));
    TEST_ESP_OK(esp_event_loop_create_default());
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_STATE, esp_event_loop_create_default());
    TaskHandle_t task = xTaskGetHandle("sys_evt");
    TEST_ASSERT_NOT_NULL(task);
    TEST_ASSERT_EQUAL(20, uxTaskPriorityGet(task));
    TEST_ASSERT_EQUAL(0, xTaskGetCoreID(task));
    TEST_ESP_OK(esp_event_loop_delete_default());
    vTaskDelay(10);
}

#if CONFIG_ESP_EVENT_POST_FROM_ISR
static uint32_t s_words[2];
static void changes_word(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    s_words[(int)arg] = *(uint32_t *)data;
    *(uint32_t *)data = 0;
}

TEST_CASE("events: every handler of an interrupt's event gets its own copy of the word", "[more]")
{
    esp_event_loop_args_t args = {.queue_size = 4, .task_name = NULL};
    TEST_ESP_OK(esp_event_loop_create(&args, &s_loop));
    TEST_ESP_OK(esp_event_handler_instance_register_with(s_loop, BASE_A, 1, changes_word, (void *)0, NULL));
    TEST_ESP_OK(esp_event_handler_instance_register_with(s_loop, BASE_A, 1, changes_word, (void *)1, NULL));
    uint32_t word = 0x12345678;
    TEST_ESP_OK(esp_event_isr_post_to(s_loop, BASE_A, 1, &word, 3, NULL));
    TEST_ESP_OK(esp_event_loop_run(s_loop, 0));
    TEST_ASSERT_EQUAL_HEX32(0x345678, s_words[0]);
    TEST_ASSERT_EQUAL_HEX32(0x345678, s_words[1]);
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, esp_event_isr_post_to(s_loop, BASE_A, 1, &word, 5, NULL));
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, esp_event_isr_post_to(s_loop, BASE_A, ESP_EVENT_ANY_ID, &word, 4, NULL));
    for (int i = 0; i < 4; i++) {
        TEST_ESP_OK(esp_event_isr_post_to(s_loop, BASE_B, 1, NULL, 0, NULL));
    }
    TEST_ASSERT_EQUAL(ESP_FAIL, esp_event_isr_post_to(s_loop, BASE_B, 1, &word, 4, NULL));
    TEST_ESP_OK(esp_event_loop_delete(s_loop));
}
#endif

#if CONFIG_ESP_EVENT_LOOP_PROFILING
// Takes the addresses and the times out of a dump.
static char *plain(char *text)
{
    char *to = text;
    for (char *from = text; *from;) {
        if (strncmp(from, "@0x", 3) == 0) {
            from += 3 + strspn(from + 3, "0123456789abcdef");
            *to++ = '@';
        } else if (strncmp(from, "time:", 5) == 0) {
            from += 5 + strspn(from + 5, "0123456789");
            *to++ = 't';
        } else {
            *to++ = *from++;
        }
    }
    *to = 0;
    return text;
}

TEST_CASE("events: the dump", "[more]")
{
    esp_event_loop_args_t args = {.queue_size = 1, .task_name = NULL};
    esp_event_loop_handle_t empty;
    TEST_ESP_OK(esp_event_loop_create(&args, &s_loop));
    TEST_ESP_OK(esp_event_loop_create(&args, &empty));
    TEST_ESP_OK(esp_event_handler_register_with(s_loop, BASE_A, -7, handler_0, NULL));
    TEST_ESP_OK(esp_event_handler_register_with(s_loop, BASE_A, ESP_EVENT_ANY_ID, handler_1, NULL));
    TEST_ESP_OK(esp_event_handler_register_with(s_loop, ESP_EVENT_ANY_BASE, ESP_EVENT_ANY_ID, handler_2, NULL));
    s_depth = 1; // The handlers only listen.
    TEST_ESP_OK(esp_event_post_to(s_loop, BASE_A, -7, NULL, 0, 0));
    TEST_ASSERT_EQUAL(ESP_ERR_TIMEOUT, esp_event_post_to(s_loop, BASE_A, 3, NULL, 0, 0));
    TEST_ESP_OK(esp_event_loop_run(s_loop, 0));
    s_depth = 0;
    char *text = NULL;
    size_t bytes;
    FILE *f = open_memstream(&text, &bytes);
    TEST_ASSERT_NOT_NULL(f);
    TEST_ESP_OK(esp_event_dump(f));
    fclose(f);
    puts(text);
    TEST_ASSERT_EQUAL_STRING("LOOP @,none rx:0 dr:0\n  NO HANDLERS REGISTERED\n"
                             "LOOP @,none rx:1 dr:1\n"
                             "  HANDLER @ ev:BASE_A,-7 inv:1 t us\n"
                             "  HANDLER @ ev:BASE_A,ESP_EVENT_ANY_ID inv:1 t us\n"
                             "  HANDLER @ ev:ESP_EVENT_ANY_BASE,ESP_EVENT_ANY_ID inv:1 t us\n", plain(text));
    free(text);
    TEST_ESP_OK(esp_event_loop_delete(empty));
    TEST_ESP_OK(esp_event_loop_delete(s_loop));
}
#endif

// ---- the interrupt allocator ----

static void IRAM_ATTR ram_handler(void *arg) {}
static void flash_handler(void *arg) {}

// Peripherals nothing here uses, so that they never interrupt.
static const int s_sources[] = {ETS_RMT_INTR_SOURCE, ETS_PCNT_INTR_SOURCE, ETS_LEDC_INTR_SOURCE, ETS_I2S0_INTR_SOURCE, ETS_I2S1_INTR_SOURCE,
                                ETS_PWM0_INTR_SOURCE, ETS_PWM1_INTR_SOURCE, ETS_TWAI_INTR_SOURCE, ETS_I2C_EXT0_INTR_SOURCE, ETS_I2C_EXT1_INTR_SOURCE,
                                ETS_SDIO_HOST_INTR_SOURCE, ETS_UHCI0_INTR_SOURCE, ETS_UHCI1_INTR_SOURCE, ETS_SLC0_INTR_SOURCE, ETS_SLC1_INTR_SOURCE,
                                ETS_INTERNAL_SW0_INTR_SOURCE, ETS_INTERNAL_SW1_INTR_SOURCE, ETS_INTERNAL_PROFILING_INTR_SOURCE,
                               };
#define SOURCES (sizeof(s_sources) / sizeof(s_sources[0]))

static int leads_to(int source)
{
    return source < 0 ? 0 : DPORT_REG_READ(DPORT_PRO_MAC_INTR_MAP_REG + 4 * source);
}

static void intr_sequence(uint32_t seed)
{
    static intr_handle_t handles[24];
    static int source_of[24];
    static const int flags[] = {0, 0, ESP_INTR_FLAG_LEVEL1, ESP_INTR_FLAG_LEVEL2, ESP_INTR_FLAG_LEVEL3, ESP_INTR_FLAG_LOWMED, ESP_INTR_FLAG_LEVEL2 | ESP_INTR_FLAG_LEVEL3,
                                ESP_INTR_FLAG_LEVEL4, ESP_INTR_FLAG_LEVEL5
                               };
    static uint32_t status;
    start_sum(seed);
    for (int i = 0; i < 1500; i++) {
        int n = pick(24), source = s_sources[pick(SOURCES)];
        if (!handles[n]) {
            int f = flags[pick(9)];
            f |= pick(2) ? ESP_INTR_FLAG_SHARED : 0;
            f |= pick(6) == 0 ? ESP_INTR_FLAG_EDGE : 0;
            f |= pick(3) == 0 ? ESP_INTR_FLAG_IRAM : 0;
            f |= pick(3) == 0 ? ESP_INTR_FLAG_INTRDISABLED : 0;
            uint32_t w = pick(10);
            intr_handler_t h = w == 0 || (f & ESP_INTR_FLAG_HIGH) ? NULL : w < 6 ? ram_handler : flash_handler;
            esp_err_t e = esp_intr_alloc_intrstatus(source, f, pick(4) ? 0 : (uint32_t)&status, pick(3), h, &status, &handles[n]);
            sum(e);
            source_of[n] = source;
        } else {
            source = source_of[n];
            switch (pick(5)) {
            case 0:
                sum(esp_intr_disable(handles[n]));
                break;
            case 1:
                sum(esp_intr_enable(handles[n]));
                break;
            case 2:
                sum(esp_intr_set_in_iram(handles[n], pick(2)));
                break;
            case 3:
                esp_intr_noniram_disable();
                sum(xt_utils_intr_get_enabled_mask());
                esp_intr_noniram_enable();
                break;
            default:
                sum(esp_intr_free(handles[n]));
                handles[n] = NULL;
            }
        }
        sum(esp_intr_get_intno(handles[n]));
        sum(esp_intr_get_cpu(handles[n]));
        sum(leads_to(source));
        sum(xt_utils_intr_get_enabled_mask());
    }
    char *text = NULL;
    size_t bytes;
    FILE *f = open_memstream(&text, &bytes);
    TEST_ASSERT_NOT_NULL(f);
    TEST_ESP_OK(esp_intr_dump(f));
    fclose(f);
    sum_text(text);
    if (seed == 1) {
        puts(text);
    }
    free(text);
    for (int n = 0; n < 24; n++) {
        if (handles[n]) {
            sum(esp_intr_free(handles[n]));
            handles[n] = NULL;
        }
    }
}

static volatile bool s_done;
static void intr_task(void *arg)
{
    uint32_t all = 0;
    for (int seed = 1; seed <= 6; seed++) {
        intr_sequence(seed);
        all = all * 31 + s_sum;
    }
    *(uint32_t *)arg = all;
    s_done = true;
    vTaskDelete(NULL);
}

TEST_CASE("interrupts: random calls answer as in C", "[more]")
{
    uint32_t all = 0;
    // Its thousands of refusals.
    esp_log_level_set("intr_alloc", ESP_LOG_NONE);
    s_done = false;
    xTaskCreatePinnedToCore(intr_task, "intr", 6144, &all, 5, NULL, 0);
    while (!s_done) {
        vTaskDelay(10);
    }
    esp_log_level_set("intr_alloc", ESP_LOG_INFO);
    printf("interrupts: 0x%08" PRIx32 "\n", all);
    TEST_ASSERT_EQUAL_HEX32(INTERRUPTS, all);
}

TEST_CASE("interrupts: reserving, marking and refusals", "[more]")
{
    intr_handle_t h, other;
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, esp_intr_reserve(32, 0));
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, esp_intr_reserve(1, 2));
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, esp_intr_mark_shared(32, 0, false));
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, esp_intr_mark_shared(1, 2, false));
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, esp_intr_free(NULL));
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, esp_intr_enable(NULL));
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, esp_intr_disable(NULL));
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, esp_intr_set_in_iram(NULL, true));
    TEST_ASSERT_EQUAL(-1, esp_intr_get_intno(NULL));
    TEST_ASSERT_EQUAL(-1, esp_intr_get_cpu(NULL));
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, esp_intr_alloc_intrstatus(ETS_RMT_INTR_SOURCE, 0, 0x3ff00000, 0, ram_handler, NULL, &h));
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, esp_intr_alloc(ETS_INTERNAL_SW0_INTR_SOURCE, ESP_INTR_FLAG_SHARED, ram_handler, NULL, &h));

    TEST_ASSERT_TRUE(esp_intr_ptr_in_isr_region(ram_handler));
    TEST_ASSERT_FALSE(esp_intr_ptr_in_isr_region(flash_handler));
    static const struct { uint32_t p; bool in; } edges[] = {
        {0x3fffffff, false}, {0x40000000, true}, {0x4006ffff, true}, {0x40070000, false}, {0x40080000, true}, {0x400a9fff, true}, {0x400aa000, false},
        {0x400bffff, false}, {0x400c0000, true}, {0x400c1fff, true}, {0x400c2000, false}
    };
    for (int i = 0; i < 11; i++) {
        TEST_ASSERT_EQUAL(edges[i].in, esp_intr_ptr_in_isr_region((void *)edges[i].p));
    }

    // The next free one, kept from use on this core for good.
    int core = esp_cpu_get_core_id();
    TEST_ESP_OK(esp_intr_alloc(ETS_RMT_INTR_SOURCE, ESP_INTR_FLAG_LEVEL1, ram_handler, NULL, &h));
    int n = esp_intr_get_intno(h);
    TEST_ASSERT_EQUAL(core, esp_intr_get_cpu(h));
    TEST_ESP_OK(esp_intr_free(h));
    // Marked as shared it has no handler yet, and the next allocation of anything on this core is a failed assertion. So it is not
    // left that way.
    TEST_ESP_OK(esp_intr_mark_shared(n, core, true));
    TEST_ESP_OK(esp_intr_reserve(n, core));
    TEST_ESP_OK(esp_intr_alloc(ETS_RMT_INTR_SOURCE, ESP_INTR_FLAG_LEVEL1, ram_handler, NULL, &h));
    TEST_ASSERT_NOT_EQUAL(n, esp_intr_get_intno(h));
    TEST_ESP_OK(esp_intr_free(h));
    TEST_ESP_OK(esp_intr_alloc(ETS_RMT_INTR_SOURCE, ESP_INTR_FLAG_LEVEL1 | ESP_INTR_FLAG_SHARED | ESP_INTR_FLAG_IRAM, ram_handler, NULL, &h));
    TEST_ESP_OK(esp_intr_alloc(ETS_PCNT_INTR_SOURCE, ESP_INTR_FLAG_LEVEL1, ram_handler, NULL, &other));
    TEST_ASSERT_NOT_EQUAL(esp_intr_get_intno(h), esp_intr_get_intno(other));
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, esp_intr_set_in_iram(h, false));
    TEST_ESP_OK(esp_intr_free(other));
    TEST_ESP_OK(esp_intr_free(h));
}

TEST_CASE("interrupts: the switches by number and by mask", "[more]")
{
    // The CPU's two software interrupts.
    portDISABLE_INTERRUPTS();
    uint32_t before = xt_utils_intr_get_enabled_mask() & ~(1u << 7 | 1u << 29);
    esp_intr_enable_source(29);
    uint32_t one = xt_utils_intr_get_enabled_mask();
    ets_isr_unmask(1u << 7);
    uint32_t two = xt_utils_intr_get_enabled_mask();
    esp_intr_disable_source(29);
    uint32_t other = xt_utils_intr_get_enabled_mask();
    ets_isr_mask(1u << 7);
    uint32_t none = xt_utils_intr_get_enabled_mask();
    portENABLE_INTERRUPTS();
    TEST_ASSERT_EQUAL_HEX32(before | 1u << 29, one & ~(1u << 7));
    TEST_ASSERT_EQUAL_HEX32(before | 1u << 29 | 1u << 7, two);
    TEST_ASSERT_EQUAL_HEX32(before | 1u << 7, other);
    TEST_ASSERT_EQUAL_HEX32(before, none);
}

// ---- hooks ----

static volatile int s_ticks[3];
static void IRAM_ATTR tick_0(void) { s_ticks[0]++; }
static void IRAM_ATTR tick_1(void) { s_ticks[1]++; }
static volatile int s_idles[2];
static bool idle_sleeps(void) { s_idles[0]++; return true; }
static bool idle_spins(void) { s_idles[1]++; return false; }

TEST_CASE("hooks: places, and taking a hook out of all of them", "[more]")
{
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, esp_register_freertos_tick_hook_for_cpu(tick_0, CONFIG_FREERTOS_NUMBER_OF_CORES));
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, esp_register_freertos_idle_hook_for_cpu(idle_sleeps, CONFIG_FREERTOS_NUMBER_OF_CORES));
    esp_deregister_freertos_tick_hook_for_cpu(tick_0, CONFIG_FREERTOS_NUMBER_OF_CORES);
    esp_deregister_freertos_idle_hook_for_cpu(idle_sleeps, CONFIG_FREERTOS_NUMBER_OF_CORES);
    for (int core = 0; core < CONFIG_FREERTOS_NUMBER_OF_CORES; core++) {
        memset((void *)s_ticks, 0, sizeof(s_ticks));
        TEST_ESP_OK(esp_register_freertos_tick_hook_for_cpu(tick_1, core));
        int more = 0;
        while (esp_register_freertos_tick_hook_for_cpu(tick_0, core) == ESP_OK) {
            more++;
        }
        TEST_ASSERT_EQUAL(ESP_ERR_NO_MEM, esp_register_freertos_tick_hook_for_cpu(tick_0, core));
        // Of the eight, one is the interrupt watchdog's.
        TEST_ASSERT_EQUAL(6, more);
        vTaskDelay(20);
        esp_deregister_freertos_tick_hook_for_cpu(tick_0, core);
        int first = s_ticks[0], second = s_ticks[1];
        TEST_ASSERT_INT_WITHIN(6, 6 * second, first);
        TEST_ASSERT_GREATER_THAN(9, second);
        vTaskDelay(5);
        TEST_ASSERT_EQUAL(first, s_ticks[0]);
        TEST_ASSERT_GREATER_THAN(second, s_ticks[1]);
        esp_deregister_freertos_tick_hook(tick_1);
        second = s_ticks[1];
        vTaskDelay(5);
        TEST_ASSERT_EQUAL(second, s_ticks[1]);
    }
}

TEST_CASE("hooks: an idle hook that says no keeps the core awake", "[more]")
{
    memset((void *)s_idles, 0, sizeof(s_idles));
    int core = xPortGetCoreID();
    TEST_ESP_OK(esp_register_freertos_idle_hook(idle_sleeps));
    vTaskDelay(20);
    int asleep = s_idles[0];
    TEST_ASSERT_GREATER_THAN(1, asleep);
    TEST_ESP_OK(esp_register_freertos_idle_hook_for_cpu(idle_spins, core));
    s_idles[0] = 0;
    vTaskDelay(20);
    TEST_ASSERT_GREATER_THAN(5 * asleep, s_idles[0]);
    TEST_ASSERT_INT_WITHIN(1, s_idles[0], s_idles[1]);
    esp_deregister_freertos_idle_hook(idle_spins);
    esp_deregister_freertos_idle_hook(idle_sleeps);
    vTaskDelay(2);
    int last = s_idles[0];
    vTaskDelay(20);
    TEST_ASSERT_EQUAL(last, s_idles[0]);
}

// ---- calls on the other core ----

TEST_CASE("cores: every kind of interrupt from one to another", "[more]")
{
    for (int core = 0; core < CONFIG_FREERTOS_NUMBER_OF_CORES; core++) {
        esp_crosscore_int_send_freq_switch(core);
        esp_crosscore_int_send_gdb_call(core);
        esp_crosscore_int_send_yield(core);
    }
    vTaskDelay(2);
}

#if !CONFIG_FREERTOS_UNICORE
static volatile int s_step;
static void waits_for_step(void *arg)
{
    while (s_step == 0) {}
    s_step = 2;
}
static void notes(void *arg) { *(volatile int *)arg = xPortGetCoreID() + 10; }

TEST_CASE("cores: refusals, and one free call at a time", "[more]")
{
    int seen_on = 0;
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, esp_ipc_call(2, notes, &seen_on));
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, esp_ipc_call_blocking(2, notes, &seen_on));
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, esp_ipc_call_nonblocking(2, notes, &seen_on));
    TEST_ASSERT_EQUAL(0, seen_on);
    int other = !xPortGetCoreID();
    for (int core = 0; core < 2; core++) {
        TEST_ESP_OK(esp_ipc_call_blocking(core, notes, &seen_on));
        TEST_ASSERT_EQUAL(core + 10, seen_on);
    }
    s_step = 0;
    TEST_ESP_OK(esp_ipc_call_nonblocking(other, waits_for_step, NULL));
    TEST_ASSERT_EQUAL(ESP_FAIL, esp_ipc_call_nonblocking(other, notes, &seen_on));
    s_step = 1;
    vTaskDelay(5);
    TEST_ASSERT_EQUAL(2, s_step);
    seen_on = 0;
    TEST_ESP_OK(esp_ipc_call_nonblocking(other, notes, &seen_on));
    vTaskDelay(5);
    TEST_ASSERT_EQUAL(other + 10, seen_on);
    // Not blocking means the caller goes on once the function has begun.
    s_step = 0;
    TEST_ESP_OK(esp_ipc_call(other, waits_for_step, NULL));
    TEST_ASSERT_EQUAL(0, s_step);
    s_step = 1;
    vTaskDelay(5);
    TEST_ASSERT_EQUAL(2, s_step);
    vTaskSuspendAll();
    esp_err_t e = esp_ipc_call(other, notes, &seen_on);
    esp_err_t own = esp_ipc_call_nonblocking(!other, notes, &seen_on);
    xTaskResumeAll();
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_STATE, e);
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_STATE, own);
}
#endif

// ---- the task watchdog ----

static char s_told[400];
static void tell(void *opaque, const char *msg)
{
    TEST_ASSERT_EQUAL_PTR(&s_told, opaque);
    strlcat(s_told, msg, sizeof(s_told));
}

static volatile int s_rang;
void esp_task_wdt_isr_user_handler(void) { s_rang++; }

TEST_CASE("task watchdog: refusals and who is missing", "[more]")
{
    esp_task_wdt_user_handle_t user = NULL, twin = NULL;
    esp_task_wdt_config_t config = {.timeout_ms = 60, .idle_core_mask = 0, .trigger_panic = false};
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_STATE, esp_task_wdt_reset());
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_STATE, esp_task_wdt_add(NULL));
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_STATE, esp_task_wdt_delete(NULL));
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_STATE, esp_task_wdt_status(NULL));
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_STATE, esp_task_wdt_deinit());
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_STATE, esp_task_wdt_reconfigure(&config));
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_STATE, esp_task_wdt_stop());
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_STATE, esp_task_wdt_restart());
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_STATE, esp_task_wdt_add_user("x", &user));
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, esp_task_wdt_add_user(NULL, &user));
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, esp_task_wdt_add_user("x", NULL));
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, esp_task_wdt_reset_user(NULL));
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, esp_task_wdt_delete_user(NULL));
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, esp_task_wdt_init(NULL));
    config.idle_core_mask = 1 << CONFIG_FREERTOS_NUMBER_OF_CORES;
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, esp_task_wdt_init(&config));
    config.idle_core_mask = 0;
    TEST_ESP_OK(esp_task_wdt_init(&config));
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_STATE, esp_task_wdt_init(&config));
    TEST_ASSERT_EQUAL(ESP_FAIL, esp_task_wdt_print_triggered_tasks(tell, &s_told, NULL));

    // Nobody to watch: it waits.
    s_rang = 0;
    vTaskDelay(150);
    TEST_ASSERT_EQUAL(0, s_rang);

    TEST_ESP_OK(esp_task_wdt_add(NULL));
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, esp_task_wdt_add(NULL));
    TEST_ESP_OK(esp_task_wdt_status(NULL));
    TEST_ESP_OK(esp_task_wdt_add_user("first", &user));
    TEST_ESP_OK(esp_task_wdt_add_user("second", &twin));
    int cores = 0;
    s_told[0] = 0;
    TEST_ESP_OK(esp_task_wdt_print_triggered_tasks(tell, &s_told, &cores));
    char want[400];
    snprintf(want, sizeof(want), "Task watchdog got triggered. The following tasks/users did not reset the watchdog in time:"
             "\n - second%s\n - first%s\n - main (CPU 0)", CONFIG_FREERTOS_NUMBER_OF_CORES > 1 ? " (CPU 0/1)" : " (CPU 0)", CONFIG_FREERTOS_NUMBER_OF_CORES > 1 ? " (CPU 0/1)" : " (CPU 0)");
    TEST_ASSERT_EQUAL_STRING(want, s_told);
    TEST_ASSERT_EQUAL(CONFIG_FREERTOS_NUMBER_OF_CORES > 1 ? 3 : 1, cores);
    // One report only: the rest are still missing.
    TEST_ESP_OK(esp_task_wdt_reset_user(user));
    s_told[0] = 0;
    TEST_ESP_OK(esp_task_wdt_print_triggered_tasks(tell, &s_told, NULL));
    TEST_ASSERT_NULL(strstr(s_told, "first"));
    TEST_ASSERT_NOT_NULL(strstr(s_told, "second"));
    TEST_ASSERT_NOT_NULL(strstr(s_told, "main"));
    vTaskDelay(80);
    TEST_ASSERT_EQUAL(1, s_rang);
    // Everyone reports: the time starts over, and so does the list.
    for (int i = 0; i < 6; i++) {
        TEST_ESP_OK(esp_task_wdt_reset());
        TEST_ESP_OK(esp_task_wdt_reset_user(user));
        TEST_ESP_OK(esp_task_wdt_reset_user(twin));
        vTaskDelay(30);
    }
    TEST_ASSERT_EQUAL(1, s_rang);
    s_told[0] = 0;
    TEST_ESP_OK(esp_task_wdt_print_triggered_tasks(tell, &s_told, NULL));
    TEST_ASSERT_NOT_NULL(strstr(s_told, "first"));

    TEST_ESP_OK(esp_task_wdt_stop());
    vTaskDelay(150);
    TEST_ASSERT_EQUAL(1, s_rang);
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_STATE, esp_task_wdt_deinit());
    TEST_ESP_OK(esp_task_wdt_delete_user(user));
    TEST_ASSERT_EQUAL(ESP_ERR_NOT_FOUND, esp_task_wdt_delete_user(user));
    TEST_ASSERT_EQUAL(ESP_ERR_NOT_FOUND, esp_task_wdt_reset_user(user));
    TEST_ESP_OK(esp_task_wdt_delete_user(twin));
    TEST_ESP_OK(esp_task_wdt_delete(NULL));
    TEST_ASSERT_EQUAL(ESP_ERR_NOT_FOUND, esp_task_wdt_delete(NULL));
    TEST_ASSERT_EQUAL(ESP_ERR_NOT_FOUND, esp_task_wdt_status(NULL));
    TEST_ASSERT_EQUAL(ESP_ERR_NOT_FOUND, esp_task_wdt_reset());
    TEST_ESP_OK(esp_task_wdt_restart());
    TEST_ESP_OK(esp_task_wdt_deinit());
}

TEST_CASE("task watchdog: the idle tasks come and go with their mask", "[more]")
{
    esp_task_wdt_config_t config = {.timeout_ms = 200, .idle_core_mask = 1, .trigger_panic = false};
    TEST_ESP_OK(esp_task_wdt_init(&config));
    TaskHandle_t idle[2] = {xTaskGetIdleTaskHandleForCore(0), xTaskGetIdleTaskHandleForCore(CONFIG_FREERTOS_NUMBER_OF_CORES - 1)};
    for (int mask = 0; mask < 1 << CONFIG_FREERTOS_NUMBER_OF_CORES; mask++) {
        config.idle_core_mask = mask;
        TEST_ESP_OK(esp_task_wdt_reconfigure(&config));
        for (int core = 0; core < CONFIG_FREERTOS_NUMBER_OF_CORES; core++) {
            TEST_ASSERT_EQUAL(mask >> core & 1 ? ESP_OK : ESP_ERR_NOT_FOUND, esp_task_wdt_status(idle[core]));
        }
    }
    s_rang = 0;
    vTaskDelay(500);
    TEST_ASSERT_EQUAL(0, s_rang);
    TEST_ESP_OK(esp_task_wdt_deinit());
}

// ---- logs ----

TEST_CASE("logs: one of every line", "[more]")
{
    // The text itself is for comparing with gcc's by eye. Only `plain` compiles all of it in. It comes last, because the records
    // of the interrupts it takes stay.
    esp_event_loop_args_t args = {.queue_size = 2, .task_name = "loop", .task_priority = 1, .task_stack_size = 3072};
    intr_handle_t h, other;
    s_depth = 1;
    esp_log_level_set("*", ESP_LOG_VERBOSE);
    TEST_ESP_OK(esp_event_loop_create(&args, &s_loop));
    TEST_ESP_OK(esp_event_handler_register_with(s_loop, BASE_A, 1, handler_0, NULL));
    TEST_ESP_OK(esp_event_handler_register_with(s_loop, BASE_A, 1, handler_0, NULL));
    TEST_ESP_OK(esp_event_post_to(s_loop, BASE_A, 1, NULL, 0, 0));
    TEST_ESP_OK(esp_event_post_to(s_loop, BASE_B, 2, NULL, 0, 0));
    vTaskDelay(50);
    TEST_ESP_OK(esp_event_loop_delete(s_loop));
    int core = xPortGetCoreID();
    TEST_ESP_OK(esp_intr_alloc(ETS_RMT_INTR_SOURCE, ESP_INTR_FLAG_SHARED, flash_handler, NULL, &h));
    TEST_ESP_OK(esp_intr_alloc(ETS_RMT_INTR_SOURCE, ESP_INTR_FLAG_SHARED, flash_handler, NULL, &other));
    TEST_ESP_OK(esp_intr_free(h));
    TEST_ESP_OK(esp_intr_free(other));
    TEST_ESP_OK(esp_intr_alloc(ETS_RMT_INTR_SOURCE, ESP_INTR_FLAG_LEVEL2, flash_handler, NULL, &h));
    TEST_ASSERT_EQUAL(ESP_ERR_NOT_FOUND, esp_intr_alloc(ETS_RMT_INTR_SOURCE, ESP_INTR_FLAG_LEVEL2, flash_handler, NULL, &other));
    TEST_ASSERT_EQUAL(core, esp_intr_get_cpu(h));
    TEST_ESP_OK(esp_intr_free(h));
    esp_log_level_set("*", ESP_LOG_INFO);
    s_depth = 0;
}
