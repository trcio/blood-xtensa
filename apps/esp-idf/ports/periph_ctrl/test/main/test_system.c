// The same for esp_system's and esp_mm's files: what comes before a restart, the watchdog's timer and the brownout detector by
// their registers, and what is asked of the cache and the MMU in vain.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "esp_cache.h"
#include "esp32/rom/rtc.h"
#include "esp_cpu.h"
#include "esp_err.h"
#include "esp_heap_caps.h"
#include "esp_ipc_isr.h"
#include "esp_log.h"
#include "esp_memory_utils.h"
#include "esp_mmu_map.h"
#include "esp_private/brownout.h"
#include "esp_private/cache_err_int.h"
#include "esp_private/esp_cache_private.h"
#include "esp_private/esp_mmu_map_private.h"
#include "esp_private/esp_task_wdt_impl.h"
#include "esp_private/rtc_ctrl.h"
#include "esp_private/system_internal.h"
#include "esp_rom_sys.h"
#include "esp_system.h"
#include "esp_task_wdt.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "soc/dport_reg.h"
#include "soc/rtc_cntl_reg.h"
#include "soc/timer_group_reg.h"
#include "unity.h"
#include "trace.h"
#include "traces.h"

// ---- esp_system.c, esp_err.c, reset_reason.c ----

void __real_esp_restart_noos(void);
void __wrap_esp_restart_noos(void)
{
    if (catching) {
        BaseType_t state = xTaskGetSchedulerState();
        xTaskResumeAll();
        note("scheduler %d", (int)state);
        get_out("restart");
    }
    __real_esp_restart_noos();
}

#define HANDLER(n) static void before_##n(void) { note("handler " #n); }
HANDLER(0) HANDLER(1) HANDLER(2) HANDLER(3) HANDLER(4) HANDLER(5)

TEST_CASE("what runs before a restart", "[system]")
{
    static const shutdown_handler_t handlers[] = {before_0, before_1, before_2, before_3, before_4, before_5};
    begin();
    note("none %x", esp_unregister_shutdown_handler(before_0));
    for (int i = 0; i < 6; i++) {
        note("register %d: %x, again %x", i, esp_register_shutdown_handler(handlers[i]), esp_register_shutdown_handler(handlers[i]));
    }
    CATCH(esp_restart());
    note("%x %x", esp_unregister_shutdown_handler(before_1), esp_unregister_shutdown_handler(before_3));
    note("%x %x", esp_register_shutdown_handler(before_5), esp_register_shutdown_handler(before_4)); // The hole comes first.
    CATCH(esp_restart());
    for (int i = 0; i < 6; i++) {
        note("%x", esp_unregister_shutdown_handler(handlers[i]));
    }
    note("null %x", esp_unregister_shutdown_handler(NULL));
    CATCH(esp_restart());
    finish("restart", restart_trace);
}

static uint32_t s_from;
static void __attribute__((noinline)) fail_softly(void)
{
    ESP_ERROR_CHECK_WITHOUT_ABORT(ESP_ERR_NO_MEM);
}
static void __attribute__((noinline)) fail(void)
{
    ESP_ERROR_CHECK(ESP_FAIL);
}

// The message has the address, which depends on the build, though whether it is in the function that called does not, and the
// path of this file.
static void hide_address(char *line, unsigned room)
{
    char *name = strrchr(line, '/');
    if (name && !strncmp(line, "file: \"", 7)) {
        memmove(line + 7, name + 1, strlen(name + 1) + 1);
    }
    char *at = strstr(line, " at 0x4");
    if (at && strlen(at) >= 13) {
        uint32_t address = strtoul(at + 4, NULL, 16);
        bool inside = address > s_from && address < s_from + 64;
        memmove(at + 4, at + 14, strlen(at + 14) + 1);
        strlcat(line, inside ? "from there\n" : "from elsewhere\n", room);
    }
}

TEST_CASE("a failed error check says what and where", "[system]")
{
    begin();
    change_line = hide_address;
    s_from = (uint32_t)fail_softly;
    fail_softly();
    s_from = (uint32_t)fail;
    CATCH(fail());
    _esp_error_check_failed_without_abort(0x1234567, "file", -5, "function", "expression");
    change_line = NULL;
    finish("errors", errors_trace);
}

TEST_CASE("the hint a reset leaves", "[system]")
{
    static const uint32_t kept[] = {0, 0x80000000, 0x80040004, 0x00040004, 0x80040005, 0xffffffff, 0x80017fff, 0xffff7fff, 0x80048004};
    const uint32_t before = REG_READ(RTC_RESET_CAUSE_REG);
    begin();
    for (int i = 0; i < sizeof(kept) / sizeof(kept[0]); i++) {
        REG_WRITE(RTC_RESET_CAUSE_REG, kept[i]);
        note("%08lx: %x", kept[i], esp_reset_reason_get_hint());
    }
    for (int hint = 0; hint < 0x8000; hint = hint * 2 + 1) {
        esp_reset_reason_set_hint(hint);
        note("%x: %08lx %x", hint, REG_READ(RTC_RESET_CAUSE_REG), esp_reset_reason_get_hint());
    }
    CATCH(esp_reset_reason_set_hint(0x8000));
    REG_WRITE(RTC_RESET_CAUSE_REG, before);
    finish("hint", hint_trace);
}

// ---- task_wdt_impl_timergroup.c, brownout.c, cache_err_int.c, esp_ipc_isr.c ----

static volatile int s_barks;
static void *s_timer;
static void IRAM_ATTR bark(void *arg)
{
    s_barks++;
    esp_task_wdt_impl_timeout_triggered(s_timer);
}

static void note_timer(const char *what)
{
    note("%s: %08lx %08lx %08lx %08lx, clock %lx, interrupt %lx", what, REG_READ(TIMG_WDTCONFIG0_REG(0)), REG_READ(TIMG_WDTCONFIG1_REG(0)),
         REG_READ(TIMG_WDTCONFIG2_REG(0)), REG_READ(TIMG_WDTCONFIG3_REG(0)), DPORT_REG_READ(DPORT_PERIP_CLK_EN_REG) & DPORT_TIMERGROUP_CLK_EN,
         REG_READ(TIMG_INT_ENA_TIMERS_REG(0)) & TIMG_WDT_INT_ENA);
}

TEST_CASE("the task watchdog's timer", "[system]")
{
    esp_task_wdt_config_t config = {.timeout_ms = 40};
    begin();
    note("%x %x", esp_task_wdt_impl_timer_allocate(NULL, bark, &s_timer), esp_task_wdt_impl_timer_allocate(&config, bark, NULL));
    note("%x %x", esp_task_wdt_impl_timer_reconfigure(NULL, &config), esp_task_wdt_impl_timer_reconfigure((void *)4, NULL));
    note("%x %x %x", esp_task_wdt_impl_timer_feed(NULL), esp_task_wdt_impl_timer_stop(NULL), esp_task_wdt_impl_timer_restart(NULL));
    esp_task_wdt_impl_timer_free(NULL);
    esp_task_wdt_impl_timeout_triggered(NULL);
    for (int round = 0; round < 2; round++) {
        note("allocate %x", esp_task_wdt_impl_timer_allocate(&config, bark, &s_timer));
        note_timer("allocated");
        s_barks = 0;
        note("restart %x", esp_task_wdt_impl_timer_restart(s_timer));
        note_timer("on");
        for (int i = 0; i < 8; i++) {
            vTaskDelay(pdMS_TO_TICKS(20));
            esp_task_wdt_impl_timer_feed(s_timer);
        }
        note("fed: %d", s_barks);
        vTaskDelay(pdMS_TO_TICKS(100));
        note("twice too late: %d", s_barks);
        config.timeout_ms = 100;
        note("reconfigure %x", esp_task_wdt_impl_timer_reconfigure(s_timer, &config));
        note_timer("reconfigured");
        note("stop %x", esp_task_wdt_impl_timer_stop(s_timer));
        note_timer("off");
        s_barks = 0;
        vTaskDelay(pdMS_TO_TICKS(150));
        note("off: %d", s_barks);
        esp_task_wdt_impl_timer_free(s_timer);
        note("clock %lx", DPORT_REG_READ(DPORT_PERIP_CLK_EN_REG) & DPORT_TIMERGROUP_CLK_EN);
        config.timeout_ms = 40;
    }
    finish("watchdog", watchdog_trace);
}

static intr_handler_t s_brownout;
esp_err_t __real_rtc_isr_register(intr_handler_t handler, void *arg, uint32_t mask, uint32_t flags);
esp_err_t __wrap_rtc_isr_register(intr_handler_t handler, void *arg, uint32_t mask, uint32_t flags)
{
    if (mask == RTC_CNTL_BROWN_OUT_INT_ENA_M) {
        s_brownout = handler;
        if (catching) {
            note("register %p %lx %lx", arg, mask, flags);
        }
    }
    return __real_rtc_isr_register(handler, arg, mask, flags);
}

IRAM_ATTR void __wrap_esp_rom_software_reset_system(void)
{
    if (catching) {
#if !CONFIG_ESP_SYSTEM_SINGLE_CORE_MODE
        note("other core %lx %lx", REG_READ(RTC_CNTL_OPTIONS0_REG) & 0xf, REG_READ(RTC_CNTL_SW_CPU_STALL_REG) >> 20);
        esp_cpu_unstall(!xPortGetCoreID());
#endif
        get_out("reset");
    }
    extern void software_reset(void);
    software_reset();
}

static void note_brownout(const char *what)
{
    note("%s: %08lx %lx", what, REG_READ(RTC_CNTL_BROWN_OUT_REG) & 0x7fffffff, REG_READ(RTC_CNTL_INT_ENA_REG) & RTC_CNTL_BROWN_OUT_INT_ENA_M);
}

TEST_CASE("the brownout detector", "[system]")
{
    begin();
    note_brownout("at start");
    esp_brownout_disable();
    note_brownout("off");
    esp_brownout_disable();
    CATCH(esp_brownout_init());
    note_brownout("on");
#if CONFIG_ESP_SYSTEM_BROWNOUT_INTR
    // Its interrupt, without a brownout.
    const uint32_t before = REG_READ(RTC_RESET_CAUSE_REG);
    portDISABLE_INTERRUPTS();
    CATCH(s_brownout(NULL));
    portENABLE_INTERRUPTS();
    note("hint %x", esp_reset_reason_get_hint());
    REG_WRITE(RTC_RESET_CAUSE_REG, before);
#endif
    finish("brownout", brownout_trace);
}

TEST_CASE("the cache's error interrupt", "[system]")
{
    begin();
    note("nobody %d", esp_cache_err_get_cpuid());
    note("%08lx", DPORT_REG_READ(DPORT_CACHE_IA_INT_EN_REG));
    DPORT_REG_WRITE(DPORT_CACHE_IA_INT_EN_REG, 0);
    portDISABLE_INTERRUPTS();
    esp_cache_err_int_init();
    portENABLE_INTERRUPTS();
    note("one core %d", DPORT_REG_READ(DPORT_CACHE_IA_INT_EN_REG) == (xPortGetCoreID() ? 0x3f : 0xfc000));
    DPORT_REG_WRITE(DPORT_CACHE_IA_INT_EN_REG, portNUM_PROCESSORS > 1 ? 0xfc03f : 0xfc000);
    finish("cache_error", cache_error_trace);
}

#if CONFIG_ESP_IPC_ISR_ENABLE
static volatile uint32_t s_ticks[2];
static void IRAM_ATTR run_on(void *arg)
{
    while (!*(volatile bool *)arg) {
        s_ticks[1]++;
    }
    s_ticks[0] = 1;
    vTaskDelete(NULL);
}
static bool IRAM_ATTR stands_still(void)
{
    uint32_t before = s_ticks[1];
    esp_rom_delay_us(20);
    return s_ticks[1] == before;
}

TEST_CASE("stalling the other core, and one release too many", "[system]")
{
    static volatile bool stop;
    stop = false;
    xTaskCreatePinnedToCore(run_on, "run", 2048, (void *)&stop, 5, NULL, !xPortGetCoreID());
    vTaskDelay(2);
    begin();
    bool seen[12];
    int n = 0;
    seen[n++] = stands_still();
    esp_ipc_isr_stall_other_cpu();
    seen[n++] = stands_still();
    esp_ipc_isr_stall_other_cpu();
    esp_ipc_isr_release_other_cpu();
    seen[n++] = stands_still();
    seen[n++] = xPortCanYield();
    esp_ipc_isr_release_other_cpu();
    seen[n++] = xPortCanYield();
    seen[n++] = stands_still();
    esp_ipc_isr_stall_pause();
    esp_ipc_isr_stall_other_cpu();
    seen[n++] = stands_still();
    esp_ipc_isr_release_other_cpu();
    esp_ipc_isr_stall_resume();
    esp_ipc_isr_stall_abort();
    esp_ipc_isr_stall_other_cpu();
    seen[n++] = stands_still();
    esp_ipc_isr_stall_resume();
    esp_ipc_isr_stall_other_cpu();
    seen[n++] = stands_still();
    esp_ipc_isr_release_other_cpu();
    seen[n++] = stands_still();
    for (int i = 0; i < n; i++) {
        note("%d", seen[i]);
    }
    CATCH(esp_ipc_isr_release_other_cpu());
    esp_ipc_isr_stall_other_cpu(); // Back to none.
    note("%d", stands_still());
    stop = true;
    vTaskDelay(5);
    finish("stalls", stalls_trace);
}
#endif

// ---- heap_align_hw.c, esp_cache.c ----

void esp_heap_adjust_alignment_to_hw(size_t *p_alignment, size_t *p_size, uint32_t *p_caps);

TEST_CASE("what the hardware asks of an allocation", "[memory]")
{
    static const uint32_t caps[] = {
        0, MALLOC_CAP_8BIT, MALLOC_CAP_DMA, MALLOC_CAP_DMA_DESC_AHB, MALLOC_CAP_DMA_DESC_AXI, MALLOC_CAP_CACHE_ALIGNED, MALLOC_CAP_SIMD,
        MALLOC_CAP_DMA | MALLOC_CAP_SPIRAM, MALLOC_CAP_CACHE_ALIGNED | MALLOC_CAP_SPIRAM, MALLOC_CAP_DMA_DESC_AHB | MALLOC_CAP_SPIRAM, 0xffffffff
    };
    begin();
    for (int i = 0; i < sizeof(caps) / sizeof(caps[0]); i++) {
        for (size_t alignment = 1; alignment <= 256; alignment *= 4) {
            size_t a = alignment, size = 77;
            uint32_t c = caps[i];
            esp_heap_adjust_alignment_to_hw(&a, &size, &c);
            note("%lx %d: %d %d %lx", caps[i], (int)alignment, (int)a, (int)size, c);
        }
    }
    finish("alignments", alignments_trace);
}

#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
TEST_CASE("the cache: what is refused, and allocations by the line", "[memory]")
{
    static const uint32_t starts[] = {0, 0x3f400000, 0x3f400004, 0x3f800000, 0x3ffb0000, 0x400d0000, 0x40080000, 0xfffffff0};
    // Only what changes nothing: sending the cache's lines back to memory, and what is refused before that.
    static const uint8_t asked[] = {0, 1, 2, 4, 6, 0xa, 0xc, 0x10, 0x14, 0x20, 0x24, 0x26, 0x2a, 0x30};
    begin();
    for (int i = 0; i < sizeof(starts) / sizeof(starts[0]); i++) {
        for (int size = 0; size <= 32; size += 16) {
            for (int j = 0; j < sizeof(asked); j++) {
                note("%lx %d %x: %x", starts[i], size, asked[j], esp_cache_msync((void *)starts[i], size, asked[j]));
            }
        }
    }
#define SIZES(call) do { void *p = (void *)1; size_t got = 1; esp_err_t code = call; note(#call " %x %d %d", code, (int)got, p != NULL && p != (void *)1); \
        if (code == ESP_OK) { note("zeros %d", !((uint8_t *)p)[0] && !memcmp(p, p + 1, 39)); free(p); } } while (0)
    note("%x", esp_cache_aligned_malloc(4, MALLOC_CAP_DMA, NULL, NULL));
    note("%x", esp_cache_aligned_calloc(4, 4, MALLOC_CAP_DMA, NULL, NULL));
    note("%x %x", esp_cache_aligned_malloc_prefer(4, NULL, NULL, 0), esp_cache_aligned_calloc_prefer(4, 4, NULL, NULL, 0));
    note("%x", esp_cache_get_alignment(MALLOC_CAP_DMA, NULL));
    SIZES(esp_cache_aligned_calloc(5, 9, MALLOC_CAP_DMA, &p, &got));
    // MALLOC_CAP_INTERNAL alone may find instruction RAM, which both builds then fail to clear by bytes.
    SIZES(esp_cache_aligned_calloc(41, 1, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT, &p, NULL));
    SIZES(esp_cache_aligned_calloc(41, 1, MALLOC_CAP_8BIT, &p, &got));
    SIZES(esp_cache_aligned_calloc(41, 1, MALLOC_CAP_SPIRAM, &p, &got));
    SIZES(esp_cache_aligned_calloc(0x10000, 0x10000, MALLOC_CAP_DMA, &p, &got));
    SIZES(esp_cache_aligned_calloc(0x7fffffff, 1, MALLOC_CAP_DMA, &p, &got));
    SIZES(esp_cache_aligned_calloc_prefer(41, 1, &p, &got, 0));
    SIZES(esp_cache_aligned_calloc_prefer(41, 1, &p, &got, 3, MALLOC_CAP_SPIRAM, MALLOC_CAP_8BIT, MALLOC_CAP_DMA));
    SIZES(esp_cache_aligned_calloc_prefer(41, 1, &p, &got, 2, MALLOC_CAP_SPIRAM, MALLOC_CAP_8BIT));
    SIZES(esp_cache_aligned_calloc_prefer(0x10001, 0x10000, &p, &got, 1, MALLOC_CAP_DMA));
    void *p = (void *)1;
    size_t got = 0;
    note("%x %d", esp_cache_aligned_malloc(33, MALLOC_CAP_DMA, &p, &got), (int)got);
    free(p);
    note("%x %d", esp_cache_aligned_malloc_prefer(33, &p, &got, 2, MALLOC_CAP_SPIRAM, MALLOC_CAP_INTERNAL), (int)got);
    free(p);
    note("%x %d", esp_cache_aligned_malloc_prefer(33, &p, &got, 1, MALLOC_CAP_SPIRAM), p == NULL);
    for (int caps = 0; caps < 2; caps++) {
        got = 99;
        note("%x", esp_cache_get_alignment(caps ? MALLOC_CAP_SPIRAM : 0, &got));
        note("%d", (int)got);
    }
    finish("cache", cache_trace);
}

// ---- esp_mmu_map.c ----

#define PAGE CONFIG_MMU_PAGE_SIZE

// Where the free pages begin follows the size of the app, so every address in them is written from there on: `D` and `C` for
// the data's and the code's addresses, `d` and `c` for the MMU's own numbers of them, `m` and `n` for the largest hole.
static uint32_t s_bases[2], s_free[2];
static void from_bases(char *line, unsigned room)
{
    char out[400];
    unsigned n = 0;
    for (char *p = line; *p && n < sizeof(out) - 24;) {
        if (p[0] != '0' || p[1] != 'x') {
            out[n++] = *p++;
            continue;
        }
        char *end;
        uint32_t v = strtoul(p, &end, 16);
        const char *name = "0x";
        for (int i = 0; i < 2; i++) {
            const uint32_t base = s_bases[i], linear = base & 0x1ffffff, top = i ? 0x400000 : 0x1800000;
            if (v >= base && v < (base & ~0x1ffffff) + top) {
                name = i ? "C+" : "D+", v -= base;
            } else if (v >= linear && v < top) {
                name = i ? "c+" : "d+", v -= linear;
            } else if (v <= s_free[i] && v + 0x200000 > s_free[i] && v >= 0x100000) {
                name = i ? "n-" : "m-", v = s_free[i] - v;
            } else {
                continue;
            }
            break;
        }
        n += sprintf(out + n, "%s%lx", name, v);
        p = end;
    }
    out[n] = 0;
    strlcpy(line, out, room);
}

static void note_map(void)
{
    char *text = NULL;
    size_t size = 0;
    FILE *f = open_memstream(&text, &size);
    note("dump %x", esp_mmu_map_dump_mapped_blocks(f));
    fclose(f);
    for (char *line = strtok(text, "\n"); line; line = strtok(NULL, "\n")) {
        // The columns move with the addresses.
        char packed[128];
        int n = 0;
        for (char *p = line; *p; p++) {
            if (*p != ' ' || (n && packed[n - 1] != ' ')) {
                packed[n++] = *p;
            }
        }
        packed[n] = 0;
        note("%s", packed);
    }
    free(text);
}

TEST_CASE("the MMU's map: holes, overlaps and refusals", "[memory]")
{
    const mmu_mem_caps_t data = MMU_MEM_CAP_READ | MMU_MEM_CAP_32BIT | MMU_MEM_CAP_8BIT, code = MMU_MEM_CAP_EXEC | MMU_MEM_CAP_32BIT;
    void *p[12] = {0};
    size_t free_bytes = 0;
    for (int i = 0; i < 2; i++) {
        TEST_ESP_OK(esp_mmu_map_get_max_consecutive_free_block_size(i ? code : data, MMU_TARGET_FLASH0, &free_bytes));
        s_free[i] = free_bytes;
        TEST_ESP_OK(esp_mmu_map(0, PAGE, MMU_TARGET_FLASH0, i ? code : data, 0, &p[i]));
        s_bases[i] = (uint32_t)p[i];
        TEST_ESP_OK(esp_mmu_unmap(p[i]));
    }
    begin();
    change_line = from_bases;
    note_map();
#define MAP(i, from, pages, caps, flags) do { \
        esp_err_t code_ = esp_mmu_map((from) * PAGE, (pages) * PAGE, MMU_TARGET_FLASH0, caps, flags, &p[i]); \
        note("map %d at %d, %d pages, %x: %x 0x%lx", i, from, pages, (int)(flags), code_, (uint32_t)p[i]); \
    } while (0)
    MAP(0, 0, 1, data, 0);
    MAP(1, 2, 3, data, 0);
    MAP(2, 6, 2, data, 0);
    MAP(3, 9, 1, data, 0);
    MAP(4, 0, 4, code, 0);
    note_map();
    MAP(5, 3, 1, data, 0);     // Inside the second.
    MAP(5, 1, 2, data, 0);     // Over an edge, each way.
    MAP(5, 4, 2, data, 0);
    MAP(5, 1, 5, data, 0);     // Around it.
    MAP(5, 4, 2, data, ESP_MMU_MMAP_FLAG_PADDR_SHARED);
    MAP(6, 2, 3, data, ESP_MMU_MMAP_FLAG_PADDR_SHARED);
    note_map();
    for (int i = 0; i < 13; i++) {
        mmu_mem_caps_t caps = 0;
        esp_err_t found = esp_mmu_paddr_find_caps(i * PAGE + 5, &caps);
        note("caps of %d: %x %x", i, found, caps);
    }
    note("%x", esp_mmu_paddr_find_caps(0, NULL));
    // Holes: the first that is large enough, and the largest.
    note("unmap %x %x", esp_mmu_unmap(p[1]), esp_mmu_unmap(p[1]));
    note("unmap %x", esp_mmu_unmap(p[3]));
    MAP(1, 20, 1, data, 0);
    MAP(3, 22, 4, data, 0);
    MAP(7, 30, 2, data, 0);
    note_map();
    note("%x", esp_mmu_map_dump_mapped_blocks_private());
    for (int i = 0; i < 8; i++) {
        if (i == 6) {
            continue;
        }
        esp_paddr_t paddr = 0;
        mmu_target_t target = 0;
        esp_err_t there = esp_mmu_vaddr_to_paddr((char *)p[i] + 0x123, &paddr, &target);
        note("%d is of 0x%lx: %x %x", i, (uint32_t)paddr, there, target);
        void *back = NULL;
        there = esp_mmu_paddr_to_vaddr(paddr, target, i == 4 ? MMU_VADDR_INSTRUCTION : MMU_VADDR_DATA, &back);
        note("and back %x", there);
        note("same bytes %d", !memcmp(p[0], p[0], 64));
    }
    for (int caps = 0; caps < 32; caps++) {
        for (int target = 0; target < 4; target++) {
            size_t most = 0x55;
            esp_err_t there = esp_mmu_map_get_max_consecutive_free_block_size(caps, target, &most);
            note("most for %x of %x: %x 0x%x", caps, target, there, (unsigned)most);
        }
    }
    note("%x", esp_mmu_map_get_max_consecutive_free_block_size(data, MMU_TARGET_FLASH0, NULL));
    void *q = (void *)0x77;
    note("%x", esp_mmu_map(0, PAGE, MMU_TARGET_FLASH0, data, 0, NULL));
    note("%x", esp_mmu_map(0, PAGE, MMU_TARGET_PSRAM0, data, 0, &q));
    note("%x", esp_mmu_map(4, PAGE, MMU_TARGET_FLASH0, data, 0, &q));
    note("%x", esp_mmu_map(0, PAGE, MMU_TARGET_FLASH0, code | MMU_MEM_CAP_WRITE, 0, &q));
    note("%x", esp_mmu_map(0, PAGE, MMU_TARGET_FLASH0, code | MMU_MEM_CAP_8BIT, 0, &q));
    note("%x", esp_mmu_map(0, 0x400000, MMU_TARGET_FLASH0, data, 0, &q));
    note("%x", esp_mmu_map(0, PAGE, MMU_TARGET_FLASH0, data | MMU_MEM_CAP_WRITE, 0, &q));
    note("%x %x", esp_mmu_unmap(NULL), esp_mmu_unmap((void *)0x3ffb0000));
    note("%x", esp_mmu_unmap((char *)p[3] + PAGE));
    note("%x", esp_mmu_unmap((void *)0x3f7f0000));
    esp_paddr_t paddr;
    mmu_target_t target;
    note("%x %x", esp_mmu_vaddr_to_paddr(NULL, &paddr, &target), esp_mmu_vaddr_to_paddr(p[0], NULL, &target));
    note("%x %x", esp_mmu_vaddr_to_paddr(&paddr, &paddr, &target), esp_mmu_vaddr_to_paddr((void *)0x3f7f0000, &paddr, &target));
    note("%x %x", esp_mmu_paddr_to_vaddr(0, MMU_TARGET_FLASH0, MMU_VADDR_DATA, NULL), esp_mmu_paddr_to_vaddr(0x3f0000, MMU_TARGET_FLASH0, MMU_VADDR_DATA, &q));
    for (int i = 0; i < 8; i++) {
        note("unmap %d: %x", i, esp_mmu_unmap(p[i]));
    }
    note_map();
    // Taken for good, so a restart follows this case in every run.
    const void *kept = NULL;
    note("%x", esp_mmu_map_reserve_block_with_caps(PAGE, data, MMU_TARGET_FLASH0, NULL));
    note("%x", esp_mmu_map_reserve_block_with_caps(PAGE, code | MMU_MEM_CAP_8BIT, MMU_TARGET_FLASH0, &kept));
    note("%x", esp_mmu_map_reserve_block_with_caps(0x1000000, data, MMU_TARGET_FLASH0, &kept));
    note("%x", esp_mmu_map_reserve_block_with_caps(1, data, MMU_TARGET_FLASH0, &kept));
    note("0x%lx", (uint32_t)kept);
    note("%x", esp_mmu_map_reserve_block_with_caps(PAGE + 1, code, MMU_TARGET_FLASH0, &kept));
    note("0x%lx", (uint32_t)kept);
    note_map();
    change_line = NULL;
    finish("map", map_trace);
}
