// What IDF's own tests of LEDC and MCPWM never look at: the registers after each call, every refusal and its log line, and
// fades too long for the hardware. Each case writes down what it sees, and traces.h holds what gcc's build of IDF's C wrote:
// a case says what the C does, right or wrong. A case that differs prints its whole trace.
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "driver/gpio.h"
#include "driver/ledc.h"
#include "driver/mcpwm_prelude.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "soc/ledc_struct.h"
#include "soc/mcpwm_struct.h"
#include "unity.h"
#include "traces.h"

static char s_trace[24576];
static size_t s_used;

static void add(const char *text)
{
    size_t n = strlen(text);
    TEST_ASSERT_LESS_THAN(sizeof(s_trace), s_used + n + 1);
    memcpy(s_trace + s_used, text, n + 1);
    s_used += n;
}

static void note(const char *format, ...)
{
    char line[256];
    va_list args;
    va_start(args, format);
    vsnprintf(line, sizeof(line) - 1, format, args);
    va_end(args);
    strcat(line, "\n");
    add(line);
}

// Whether the clock in use is the RC oscillator, measured anew by each boot: its dividers are never the same twice.
static bool s_measured;

// The two drivers' log lines, without their times and addresses, and without what was measured.
static int note_log(const char *format, va_list args)
{
    char line[320], out[320], *to = out;
    int n = vsnprintf(line, sizeof(line), format, args);
    if (!strstr(line, " ledc: ") && !strstr(line, " mcpwm: ")) {
        return n;
    }
    for (const char *p = line; *p; p++) {
        if (p == line + 2 && *p == '(') {
            p = strchr(p, ')') + 1;
        } else if (!strncmp(p, "0x3ff", 5)) {
            *to++ = '@';
            p += 9;
        } else {
            *to++ = *p;
        }
    }
    *to = 0;
    char *number = strstr(out, "Calibrate RC_FAST_CLK : ");
    if ((number = number ? number : s_measured ? strstr(out, "divisor: ") : NULL)) {
        strcpy(strstr(number, ": ") + 2, "measured\n");
    }
    add(out);
    return n;
}

static vprintf_like_t s_before;

static void begin(void)
{
    s_used = 0;
    s_trace[0] = 0;
    esp_log_level_set("ledc", ESP_LOG_DEBUG);
    esp_log_level_set("mcpwm", ESP_LOG_DEBUG);
    s_before = esp_log_set_vprintf(note_log);
}

static void end(const char *name, const char *want)
{
    esp_log_set_vprintf(s_before);
    if (strcmp(want, s_trace)) {
        printf("TRACE %s\n%sEND %s\n", name, s_trace, name);
        TEST_FAIL_MESSAGE("the trace differs");
    }
}

// ---- LEDC ----

static esp_err_t ledc_timer(ledc_mode_t mode, ledc_timer_t timer, uint32_t bits, uint32_t hz, ledc_clk_cfg_t clock)
{
    ledc_timer_config_t c = {.speed_mode = mode, .timer_num = timer, .duty_resolution = bits, .freq_hz = hz, .clk_cfg = clock};
    return ledc_timer_config(&c);
}

static esp_err_t ledc_channel(ledc_mode_t mode, ledc_channel_t channel, ledc_timer_t timer, int pad, uint32_t duty, int hpoint, ledc_sleep_mode_t sleep, bool invert)
{
    ledc_channel_config_t c = {.speed_mode = mode, .channel = channel, .timer_sel = timer, .gpio_num = pad, .duty = duty, .hpoint = hpoint,
                               .sleep_mode = sleep, .flags.output_invert = invert
                              };
    return ledc_channel_config(&c);
}

static void ledc_drop_timer(ledc_mode_t mode, ledc_timer_t timer)
{
    ledc_timer_config_t c = {.speed_mode = mode, .timer_num = timer, .deconfigure = true};
    note("deconfigure %x", ledc_timer_config(&c));
    note("pause %x", ledc_timer_pause(mode, timer));
    note("deconfigure %x", ledc_timer_config(&c));
}

// The hardware clears `duty_start`, the top bit of the last word, as the next period begins: that is waited for.
static void note_channel(ledc_mode_t mode, ledc_channel_t channel)
{
    vTaskDelay(3);
    note("channel %08x %05x %08x %08x", LEDC.channel_group[mode].channel[channel].conf0.val, LEDC.channel_group[mode].channel[channel].hpoint.val,
         LEDC.channel_group[mode].channel[channel].duty.val, LEDC.channel_group[mode].channel[channel].conf1.val);
}

TEST_CASE("ledc chooses its clock and divider", "[ledc]")
{
    static const struct {
        ledc_clk_cfg_t clock;
        uint32_t bits, hz;
    } t[] = {
        {LEDC_USE_APB_CLK, 13, 5000}, {LEDC_USE_APB_CLK, 1, 40000000}, {LEDC_USE_APB_CLK, 1, 40000001}, {LEDC_USE_APB_CLK, 20, 76}, {LEDC_USE_APB_CLK, 10, 76},
        {LEDC_USE_REF_TICK, 10, 250}, {LEDC_USE_REF_TICK, 13, 5000}, {LEDC_AUTO_CLK, 13, 5000}, {LEDC_AUTO_CLK, 13, 100}, {LEDC_AUTO_CLK, 20, 20},
        {LEDC_AUTO_CLK, 10, 977}, {LEDC_AUTO_CLK, 9, 1}, {LEDC_AUTO_CLK, 20, 77}, {LEDC_AUTO_CLK, 0, 100}, {LEDC_AUTO_CLK, 21, 100}, {LEDC_AUTO_CLK, 10, 0}
    };
    begin();
    for (int mode = 0; mode < 2; mode++) {
        for (int i = 0; i < sizeof(t) / sizeof(t[0]); i++) {
            note("%d: %d bits %d Hz of %d: %x", mode, t[i].bits, t[i].hz, t[i].clock, ledc_timer(mode, 2, t[i].bits, t[i].hz, t[i].clock));
            note("%08x %x %lu", LEDC.timer_group[mode].timer[2].conf.val, LEDC.conf.val, ledc_get_freq(mode, 2));
        }
        note("set_freq %x %lu", ledc_set_freq(mode, 2, 1234), ledc_get_freq(mode, 2));
        note("set_freq %x %lu", ledc_set_freq(mode, 2, 90000000), ledc_get_freq(mode, 2));
        note("never set %lu", ledc_get_freq(mode, 3));
        ledc_drop_timer(mode, 2);
    }
    note("rst, resume %x %x", ledc_timer_rst(1, 2), ledc_timer_resume(1, 2));
    note("refused %x %x %x %x", ledc_timer_config(NULL), ledc_timer(2, 0, 10, 100, 0), ledc_timer(0, 4, 10, 100, 0), ledc_timer(0, 0, 10, 100, LEDC_USE_RC_FAST_CLK));
    note("refused %x %x %x %x %x", ledc_timer_set(2, 0, 256, 10, 0), ledc_timer_set(0, 4, 256, 10, 0), ledc_timer_rst(2, 0), ledc_timer_pause(0, 4), ledc_timer_resume(2, 0));
    note("refused %x %x %lx %lx", ledc_set_freq(2, 0, 1), ledc_set_freq(0, 4, 1), ledc_get_freq(2, 0), ledc_get_freq(0, 4));
    end("clocks", clocks_trace);
}

TEST_CASE("ledc's low-speed timers share a clock", "[ledc]")
{
    begin();
    s_measured = true;
    note("%x", ledc_timer(1, 0, 10, 100, LEDC_USE_RC_FAST_CLK));
    s_measured = false;
    note("RC_FAST: %x %d %d", LEDC.conf.val, abs((int)ledc_get_freq(1, 0) - 100) < 2, LEDC.timer_group[1].timer[0].conf.clock_divider > 15000);
    note("another: %x", ledc_timer(1, 1, 10, 100, LEDC_USE_APB_CLK));
    note("its own: %x", ledc_timer(1, 1, 10, 250, LEDC_USE_REF_TICK));
    note("the same timer: %x %x", ledc_timer(1, 0, 10, 100, LEDC_USE_APB_CLK), LEDC.conf.val);
    ledc_drop_timer(1, 0);
    // What stays powered in sleep, and who can't be.
    s_measured = true;
    note("%x", ledc_timer(1, 0, 10, 100, LEDC_USE_RC_FAST_CLK));
    s_measured = false;
    note("keeps: %x", ledc_channel(1, 3, 0, 4, 5, 6, LEDC_SLEEP_MODE_KEEP_ALIVE, true));
    note("keeps: %x", ledc_channel(1, 4, 0, 5, 5, 6, LEDC_SLEEP_MODE_KEEP_ALIVE, false));
    note("bind: %x %x", ledc_bind_channel_timer(1, 3, 2), ledc_bind_channel_timer(1, 3, 0));
    note("high: %x", ledc_channel(0, 3, 3, 4, 5, 6, LEDC_SLEEP_MODE_KEEP_ALIVE, false));
    note("high: %x", ledc_timer(0, 3, 10, 100, LEDC_USE_APB_CLK));
    ledc_drop_timer(1, 0);
    ledc_drop_timer(0, 3);
    end("shared", shared_trace);
}

TEST_CASE("ledc channels and what they refuse", "[ledc]")
{
    begin();
    for (int mode = 0; mode < 2; mode++) {
        note("%x", ledc_timer(mode, 1, 12, 5000, LEDC_USE_APB_CLK));
        note("%x", ledc_channel(mode, 5, 1, 4, 1000, 77, LEDC_SLEEP_MODE_NO_ALIVE_NO_PD, false));
        note_channel(mode, 5);
        vTaskDelay(2);
        note("duty %lu hpoint %d", ledc_get_duty(mode, 5), ledc_get_hpoint(mode, 5));
        note("fade %x", ledc_set_fade(mode, 5, 0xFFF, 0, 1023, 1022, 1021));
        note_channel(mode, 5);
        note("duty %x", ledc_set_duty_with_hpoint(mode, 5, 4096, 0xFFFFF));
        note_channel(mode, 5);
        note("duty %x", ledc_set_duty(mode, 5, 3));
        note("bind %x", ledc_bind_channel_timer(mode, 5, 3));
        note("stop %x", ledc_stop(mode, 5, 3));
        note_channel(mode, 5);
        note("stop %x", ledc_stop(mode, 5, 2));
        note("pin %x", ledc_set_pin(5, mode, 5));
        note_channel(mode, 5);
        ledc_drop_timer(mode, 1);
    }
    note("%x %x %x", ledc_channel_config(NULL), ledc_channel(0, 8, 0, 4, 0, 0, 0, 0), ledc_channel(2, 0, 0, 4, 0, 0, 0, 0));
    note("%x %x %x", ledc_channel(0, 0, 0, 34, 0, 0, 0, 0), ledc_channel(0, 0, 0, -1, 0, 0, 0, 0), ledc_channel(0, 0, 4, 4, 0, 0, 0, 0));
    note("%x %x", ledc_channel(0, 0, 0, 4, 0, 0, 3, 0), ledc_channel(0, 0, 0, 4, 0, 0, LEDC_SLEEP_MODE_NO_ALIVE_ALLOW_PD, 0));
    note("%x %x %x", ledc_set_pin(4, 0, 8), ledc_set_pin(4, 2, 0), ledc_set_pin(24, 0, 0));
    note("%x %x %x", ledc_bind_channel_timer(2, 0, 0), ledc_bind_channel_timer(0, 0, 4), ledc_isr_register(NULL, NULL, 0, NULL));
    note("%x %x %x %x", ledc_update_duty(2, 0), ledc_update_duty(0, 8), ledc_stop(2, 0, 0), ledc_stop(0, 8, 0));
    note("%x %x %x", ledc_set_fade(2, 0, 0, 0, 0, 0, 0), ledc_set_fade(0, 8, 0, 0, 0, 0, 0), ledc_set_fade(0, 0, 0, 2, 0, 0, 0));
    note("%x %x %x", ledc_set_fade(0, 0, 0, 0, 1024, 0, 0), ledc_set_fade(0, 0, 0, 0, 0, 1024, 0), ledc_set_fade(0, 0, 0, 0, 0, 0, 1024));
    note("%x %x %x", ledc_set_duty_with_hpoint(2, 0, 0, 0), ledc_set_duty_with_hpoint(0, 8, 0, 0), ledc_set_duty_with_hpoint(0, 0, 0, 0x100000));
    note("%x %x %lx %lx %d %d", ledc_set_duty(2, 0, 0), ledc_set_duty(0, 8, 0), ledc_get_duty(2, 0), ledc_get_duty(0, 8), ledc_get_hpoint(2, 0), ledc_get_hpoint(0, 8));
    end("channels", channels_trace);
}

TEST_CASE("ledc works out fades", "[ledc]")
{
    static const struct {
        uint32_t target;
        int ms;
    } t[] = {{4000, 200}, {10, 5000}, {10, 6000}, {8000, 1}, {8000, 0}, {0, 100}, {1, 3}, {8192, 7000}};
    begin();
    note("%x", ledc_timer(0, 1, 13, 2000, LEDC_USE_APB_CLK));
    note("%x", ledc_channel(0, 2, 1, 4, 0, 0, 0, 0));
    note("not installed %x", ledc_set_fade_with_time(0, 2, 100, 100));
    note("install %x again %x", ledc_fade_func_install(0), ledc_fade_func_install(0));
    note("start too soon %x", ledc_fade_start(0, 2, LEDC_FADE_NO_WAIT));
    vTaskDelay(2);
    for (int from = 0; from <= 8192; from += 4096) {
        note("from %d: %x %x", from, ledc_set_duty(0, 2, from), ledc_update_duty(0, 2));
        vTaskDelay(3);
        for (int i = 0; i < sizeof(t) / sizeof(t[0]); i++) {
            note("to %lu in %d ms: %x", t[i].target, t[i].ms, ledc_set_fade_with_time(0, 2, t[i].target, t[i].ms));
            note_channel(0, 2);
        }
        note("by steps %x", ledc_set_fade_with_step(0, 2, 100, 3, 7));
        note_channel(0, 2);
        note("no step %x", ledc_set_fade_with_step(0, 2, from ? from - 1 : 1, 1023, 1023));
        note_channel(0, 2);
    }
    note("%x %x %x %x", ledc_set_fade_with_time(2, 0, 0, 0), ledc_set_fade_with_time(0, 8, 0, 0), ledc_set_fade_with_time(0, 2, 8193, 9), ledc_cb_register(0, 2, NULL, NULL));
    note("%x %x %x", ledc_set_fade_with_step(0, 2, 1, 0, 1), ledc_set_fade_with_step(0, 2, 1, 1024, 1), ledc_set_fade_with_step(0, 2, 1, 1, 0));
    note("%x %x %x", ledc_set_fade_with_step(0, 2, 1, 1, 1024), ledc_set_fade_with_step(0, 2, 8193, 1, 1), ledc_set_duty_and_update(0, 2, 8193, 0));
    note("%x %x", ledc_set_duty_and_update(0, 2, 1, 0x100000), ledc_set_fade_time_and_start(0, 2, 1, 1, LEDC_FADE_MAX));
    note("%x %x %x", ledc_set_fade_step_and_start(0, 2, 1, 1, 1, LEDC_FADE_MAX), ledc_set_fade_step_and_start(0, 2, 1, 0, 1, 0), ledc_fade_start(0, 2, LEDC_FADE_MAX));
    note("both %x", ledc_set_duty_and_update(0, 2, 55, 66));
    note_channel(0, 2);
    ledc_fade_func_uninstall();
    ledc_drop_timer(0, 1);
    end("fades", fades_trace);
}

static ledc_cb_param_t s_event;
static volatile int s_calls;

static IRAM_ATTR bool on_fade(const ledc_cb_param_t *event, void *user)
{
    s_event = *event;
    s_calls += (int)user;
    return false;
}

TEST_CASE("ledc goes on where a hardware fade ends", "[ledc]")
{
    static const struct {
        uint32_t from, to, scale, cycles;
    } t[] = {{0, 3000, 1, 1}, {3000, 5, 10, 1}, {5, 4090, 1, 1}, {4096, 0, 7, 2}, {0, 4096, 1000, 1}, {4096, 4095, 1, 1}, {100, 101, 1, 1}, {100, 100, 1, 1}};
    begin();
    note("%x", ledc_fade_func_install(0));
    for (int mode = 0; mode < 2; mode++) {
        note("%x", ledc_timer(mode, 1, 12, 10000, LEDC_USE_APB_CLK));
        note("%x", ledc_channel(mode, 7, 1, 4, 0, 0, 0, 0));
        ledc_cbs_t callbacks = {.fade_cb = on_fade};
        note("%x", ledc_cb_register(mode, 7, &callbacks, (void *)1));
        for (int i = 0; i < sizeof(t) / sizeof(t[0]); i++) {
            note("from %lu %x", t[i].from, ledc_set_duty_and_update(mode, 7, t[i].from, 0));
            vTaskDelay(3);
            s_calls = 0;
            int64_t began = esp_timer_get_time();
            note("to %lu %x", t[i].to, ledc_set_fade_step_and_start(mode, 7, t[i].to, t[i].scale, t[i].cycles, LEDC_FADE_WAIT_DONE));
            int took = esp_timer_get_time() - began;
            int least = abs((int)t[i].to - (int)t[i].from) / t[i].scale * t[i].cycles * 100;
            vTaskDelay(1);
            note("duty %lu, called %d: %d %d %d %d, on time %d", ledc_get_duty(mode, 7), s_calls, s_event.event, s_event.speed_mode, s_event.channel, s_event.duty,
                 took > least - 500 && took < least + 2500);
        }
        note("timed %x", ledc_set_fade_time_and_start(mode, 7, 4000, 300, LEDC_FADE_NO_WAIT));
        note("waits for it %x", ledc_set_duty(mode, 7, 9));
        note("duty %lu", ledc_get_duty(mode, 7));
        ledc_drop_timer(mode, 1);
    }
    ledc_fade_func_uninstall();
    end("long", long_trace);
}

TEST_CASE("ledc finds a duty resolution", "[ledc]")
{
    static const uint32_t clocks[] = {80000000, 1000000, 8500000}, hz[] = {1, 50, 76, 77, 78, 1000, 5000, 9000, 333333, 500000, 700000, 1000000, 26666667, 40000000};
    begin();
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < sizeof(hz) / sizeof(hz[0]); j++) {
            if (hz[j] <= clocks[i]) {
                note("%lu %lu: %lu", clocks[i], hz[j], ledc_find_suitable_duty_resolution(clocks[i], hz[j]));
            }
        }
    }
    end("resolution", resolution_trace);
}

// ---- MCPWM ----

static mcpwm_dev_t *const s_dev[] = {&MCPWM0, &MCPWM1};

static mcpwm_timer_handle_t new_timer(int group, uint32_t hz, uint32_t period, mcpwm_timer_count_mode_t mode, int priority, uint32_t flags)
{
    mcpwm_timer_handle_t timer = NULL;
    mcpwm_timer_config_t c = {.group_id = group, .resolution_hz = hz, .period_ticks = period, .count_mode = mode, .intr_priority = priority,
                              .flags.update_period_on_empty = flags & 1, .flags.update_period_on_sync = flags >> 1 & 1, .flags.allow_pd = flags >> 2 & 1
                             };
    note("timer %d: %x", group, mcpwm_new_timer(&c, &timer));
    return timer;
}

static mcpwm_oper_handle_t new_oper(int group, int priority, uint32_t flags)
{
    mcpwm_oper_handle_t oper = NULL;
    mcpwm_operator_config_t c = {.group_id = group, .intr_priority = priority};
    memcpy(&c.flags, &flags, 4);
    note("operator %d: %x", group, mcpwm_new_operator(&c, &oper));
    return oper;
}

static mcpwm_gen_handle_t new_gen(mcpwm_oper_handle_t oper, int pad, uint32_t flags)
{
    mcpwm_gen_handle_t gen = NULL;
    mcpwm_generator_config_t c = {.gen_gpio_num = pad};
    memcpy(&c.flags, &flags, 4);
    note("generator: %x", mcpwm_new_generator(oper, &c, &gen));
    return gen;
}

static mcpwm_cmpr_handle_t new_cmpr(mcpwm_oper_handle_t oper, int priority, uint32_t flags)
{
    mcpwm_cmpr_handle_t cmpr = NULL;
    mcpwm_comparator_config_t c = {.intr_priority = priority};
    memcpy(&c.flags, &flags, 4);
    note("comparator: %x", mcpwm_new_comparator(oper, &c, &cmpr));
    return cmpr;
}

static mcpwm_fault_handle_t new_fault(int group, int pad, int priority, uint32_t flags)
{
    mcpwm_fault_handle_t fault = NULL;
    mcpwm_gpio_fault_config_t c = {.group_id = group, .gpio_num = pad, .intr_priority = priority};
    memcpy(&c.flags, &flags, 4);
    note("fault %d: %x", group, mcpwm_new_gpio_fault(&c, &fault));
    return fault;
}

static mcpwm_sync_handle_t new_sync(int group, int pad, uint32_t flags)
{
    mcpwm_sync_handle_t sync = NULL;
    mcpwm_gpio_sync_src_config_t c = {.group_id = group, .gpio_num = pad};
    memcpy(&c.flags, &flags, 4);
    note("sync %d: %x", group, mcpwm_new_gpio_sync_src(&c, &sync));
    return sync;
}

static mcpwm_sync_handle_t timer_sync(mcpwm_timer_handle_t timer, mcpwm_timer_event_t event, bool pass_on)
{
    mcpwm_sync_handle_t sync = NULL;
    mcpwm_timer_sync_src_config_t c = {.timer_event = event, .flags.propagate_input_sync = pass_on};
    note("timer sync: %x", mcpwm_new_timer_sync_src(timer, &c, &sync));
    return sync;
}

static void note_timer(int group, int id)
{
    note("  %02x %08x %02x %06x %03x", s_dev[group]->clk_cfg.val, s_dev[group]->timer[id].timer_cfg0.val, s_dev[group]->timer[id].timer_cfg1.val,
         s_dev[group]->timer[id].timer_sync.val, s_dev[group]->timer_synci_cfg.val);
}

static void note_oper(int id)
{
    volatile mcpwm_operator_reg_t *o = &MCPWM0.operators[id];
    note("  %02x %04x %04x %03x %04x %06x %06x %05x %04x %04x %04x %06x %02x", o->gen_stmp_cfg.val & 0xFF, o->timestamp[0].val, o->timestamp[1].val, o->gen_cfg0.val,
         o->gen_force.val, o->generator[0].val, o->generator[1].val, o->dt_cfg.val, o->dt_fed_cfg.val, o->dt_red_cfg.val, o->carrier_cfg.val, o->fh_cfg0.val, o->fh_cfg1.val);
}

TEST_CASE("mcpwm chooses its prescalers", "[mcpwm]")
{
    static const uint32_t hz[] = {80000000, 160000000, 7000000, 1000000, 100000, 10000, 2500, 3333, 123457};
    begin();
    for (int i = 0; i < sizeof(hz) / sizeof(hz[0]); i++) {
        mcpwm_timer_handle_t timer = new_timer(1, hz[i], 100, MCPWM_TIMER_COUNT_MODE_UP, 0, 0), other;
        if (timer) {
            note_timer(1, 0);
            if ((other = new_timer(1, 1000000, 100, MCPWM_TIMER_COUNT_MODE_UP, 0, 0))) {
                note_timer(1, 1);
                note("%x", mcpwm_del_timer(other));
            }
            note("%x", mcpwm_del_timer(timer));
        }
    }
    end("prescalers", prescalers_trace);
}

TEST_CASE("mcpwm timers and their syncs", "[mcpwm]")
{
    begin();
    mcpwm_timer_handle_t t[3];
    for (int i = 0; i < 3; i++) {
        t[i] = new_timer(0, 1000000, 1001, i + 1, 2, i);
        note_timer(0, i);
    }
    TEST_ASSERT_NULL(new_timer(0, 1000000, 100, 1, 2, 0));
    TEST_ASSERT_NULL(new_timer(1, 1000000, 100, 1, 4, 0));
    TEST_ASSERT_NULL(new_timer(1, 1000000, 100, 1, 2, 4));
    TEST_ASSERT_NULL(new_timer(1, 1000000, 0, 1, 0, 0));
    TEST_ASSERT_NULL(new_timer(1, 1000000, 65536, 1, 0, 0));
    TEST_ASSERT_NULL(new_timer(1, 1000000, 1, 3, 0, 0));
    TEST_ASSERT_NULL(new_timer(2, 1000000, 100, 1, 0, 0));
    TEST_ASSERT_NULL(new_timer(-1, 1000000, 100, 1, 0, 0));
    note("%x %x", mcpwm_new_timer(NULL, &t[0]), mcpwm_del_timer(NULL));
    for (int i = 0; i < 3; i++) {
        note("period %x %x %x", mcpwm_timer_set_period(t[i], 65535), mcpwm_timer_set_period(t[i], 65536), mcpwm_timer_set_period(t[i], 1));
        note_timer(0, i);
        note("%x", mcpwm_timer_set_period(t[i], 131070));
        note_timer(0, i);
    }
    mcpwm_timer_event_callbacks_t none = {};
    note("%x %x", mcpwm_timer_register_event_callbacks(NULL, &none, NULL), mcpwm_timer_register_event_callbacks(t[0], NULL, NULL));
    note("%x %x %x", mcpwm_timer_start_stop(t[0], 0), mcpwm_timer_disable(t[0]), mcpwm_timer_enable(t[0]));
    note("%x %x %x", mcpwm_timer_enable(t[0]), mcpwm_del_timer(t[0]), mcpwm_timer_register_event_callbacks(t[0], &none, NULL));
    for (int i = 0; i < 5; i++) {
        note("%x %x", mcpwm_timer_start_stop(t[0], i), MCPWM0.timer[0].timer_cfg1.val);
    }
    note("%x", mcpwm_timer_disable(t[0]));

    mcpwm_sync_handle_t s = NULL, taken = NULL;
    static const mcpwm_soft_sync_config_t soft_config = {};
    note("%x %x", mcpwm_new_soft_sync_src(&soft_config, &s), mcpwm_soft_sync_activate(s));
    mcpwm_sync_handle_t sources[] = {s, timer_sync(t[1], MCPWM_TIMER_EVENT_EMPTY, false), new_sync(0, 4, 0), new_sync(0, 5, 0xD), NULL};
    note_timer(0, 1);
    TEST_ASSERT_NULL(taken = timer_sync(t[1], MCPWM_TIMER_EVENT_FULL, false));
    TEST_ASSERT_NULL(taken = timer_sync(t[2], MCPWM_TIMER_EVENT_INVALID, false));
    TEST_ASSERT_NOT_NULL(taken = timer_sync(t[2], MCPWM_TIMER_EVENT_INVALID, true));
    note_timer(0, 2);
    note("%x", mcpwm_del_sync_src(taken));
    TEST_ASSERT_NOT_NULL(taken = timer_sync(t[2], MCPWM_TIMER_EVENT_FULL, false));
    note_timer(0, 2);
    for (int i = 0; i < 5; i++) {
        mcpwm_timer_sync_phase_config_t phase = {.sync_src = sources[i], .count_value = 100 + i, .direction = MCPWM_TIMER_DIRECTION_UP};
        note("phase %d: %x", i, mcpwm_timer_set_phase_on_sync(t[0], &phase));
        note_timer(0, 0);
        phase.direction = MCPWM_TIMER_DIRECTION_DOWN;
        note("down %d: %x %x %x", i, mcpwm_timer_set_phase_on_sync(t[0], &phase), mcpwm_timer_set_phase_on_sync(t[1], &phase), mcpwm_timer_set_phase_on_sync(t[2], &phase));
        note_timer(0, 1);
        note_timer(0, 2);
        phase.count_value = 65536;
        note("too far %d: %x", i, mcpwm_timer_set_phase_on_sync(t[2], &phase));
    }
    note("soft %x", mcpwm_soft_sync_activate(s));
    note_timer(0, 0);
    note("soft %x %x %x", mcpwm_soft_sync_activate(s), mcpwm_soft_sync_activate(NULL), mcpwm_soft_sync_activate(sources[2]));
    note_timer(0, 0);
    mcpwm_sync_handle_t third = new_sync(0, 5, 2), elsewhere = new_sync(1, 5, 0);
    TEST_ASSERT_NULL(new_sync(0, 5, 0));
    mcpwm_timer_sync_phase_config_t far = {.sync_src = elsewhere, .direction = MCPWM_TIMER_DIRECTION_UP};
    note("another group %x", mcpwm_timer_set_phase_on_sync(t[0], &far));
    note("still used %x", mcpwm_del_timer(t[2]));
    note("%x %x %x %x %x", mcpwm_del_sync_src(third), mcpwm_del_sync_src(elsewhere), mcpwm_del_sync_src(taken), mcpwm_del_sync_src(NULL), mcpwm_new_soft_sync_src(NULL, &s));
    for (int i = 0; i < 4; i++) {
        note("%x", mcpwm_del_sync_src(sources[i]));
    }
    for (int i = 0; i < 3; i++) {
        note_timer(0, i);
        note("%x", mcpwm_del_timer(t[i]));
    }
    end("timers", timers_trace);
}

TEST_CASE("mcpwm operators, carriers and brakes", "[mcpwm]")
{
    begin();
    mcpwm_timer_handle_t timer = new_timer(0, 10000000, 1000, 1, 0, 0), far = new_timer(1, 10000000, 1000, 1, 0, 0);
    for (int flags = 0; flags < 64; flags += 7) {
        mcpwm_oper_handle_t oper = new_oper(0, 0, flags);
        note_oper(0);
        note("%x", mcpwm_del_operator(oper));
    }
    mcpwm_oper_handle_t o[3];
    for (int i = 0; i < 3; i++) {
        o[i] = new_oper(0, 0, 0);
        note("connect %x %x", mcpwm_operator_connect_timer(o[i], timer), MCPWM0.operator_timersel.val);
    }
    TEST_ASSERT_NULL(new_oper(0, 0, 0));
    TEST_ASSERT_NULL(new_oper(0, 1, 0));
    TEST_ASSERT_NULL(new_oper(5, 0, 0));
    TEST_ASSERT_NULL(new_oper(0, 7, 0));
    note("%x %x %x", mcpwm_operator_connect_timer(o[0], far), mcpwm_operator_connect_timer(NULL, timer), mcpwm_new_operator(NULL, o));
    static const struct {
        uint32_t hz, first;
        float duty;
    } c[] = {{1000000, 5, 0.5}, {1000000, 0, 0.5}, {1000000, 17, 0.5}, {10000000, 1, 0.125}, {625000, 3, 0.99}, {625000, 25, 0}, {600000, 9, 0.3}, {20000000, 1, 0.76}, {0, 0, 0}};
    for (int i = 0; i < sizeof(c) / sizeof(c[0]); i++) {
        mcpwm_carrier_config_t carrier = {.frequency_hz = c[i].hz, .first_pulse_duration_us = c[i].first, .duty_cycle = c[i].duty,
                                          .flags.invert_before_modulate = i & 1, .flags.invert_after_modulate = i >> 1 & 1
                                         };
        note("carrier %x %x", mcpwm_operator_apply_carrier(o[1], &carrier), MCPWM0.operators[1].carrier_cfg.val);
    }
    note("%x %x", mcpwm_operator_apply_carrier(NULL, NULL), mcpwm_operator_apply_carrier(o[1], NULL));

    mcpwm_fault_handle_t f[] = {new_fault(0, 4, 0, 1), new_fault(0, 5, 0, 0xC), new_fault(0, 13, 0, 2), NULL, new_fault(1, 4, 0, 0)}, soft = NULL;
    TEST_ASSERT_NULL(new_fault(0, 4, 0, 0));
    TEST_ASSERT_NULL(new_fault(3, 4, 0, 0));
    TEST_ASSERT_NULL(new_fault(0, 4, 5, 0));
    note("detect %x", MCPWM0.fault_detect.val & 0x3F);
    static const mcpwm_soft_fault_config_t soft_config = {};
    note("%x %x %x", mcpwm_new_soft_fault(&soft_config, &soft), mcpwm_new_soft_fault(NULL, &soft), mcpwm_soft_fault_activate(soft));
    f[3] = soft;
    for (int i = 0; i < 5; i++) {
        for (int mode = 0; mode < 3; mode++) {
            mcpwm_brake_config_t brake = {.fault = f[i], .brake_mode = mode, .flags.cbc_recover_on_tez = mode & 1, .flags.cbc_recover_on_tep = mode >> 1};
            note("brake %d on %d: %x %06x %x", mode, i, mcpwm_operator_set_brake_on_fault(o[2], &brake), MCPWM0.operators[2].fh_cfg0.val, MCPWM0.operators[2].fh_cfg1.val);
        }
    }
    note("unknown brake %x", mcpwm_soft_fault_activate(soft));
    for (int mode = 0; mode < 2; mode++) {
        mcpwm_brake_config_t brake = {.fault = soft, .brake_mode = mode};
        note("%x", mcpwm_operator_set_brake_on_fault(o[2], &brake));
        note("not mine %x", mcpwm_operator_set_brake_on_fault(o[1], &brake));
        note("activate %x %x %x", mcpwm_soft_fault_activate(soft), MCPWM0.operators[2].fh_cfg1.val, MCPWM0.operators[2].fh_status.val);
        note("recover %x %x", mcpwm_operator_recover_from_fault(o[2], soft), MCPWM0.operators[2].fh_cfg1.val);
    }
    note("%x %x %x", mcpwm_soft_fault_activate(NULL), mcpwm_soft_fault_activate(f[0]), mcpwm_operator_recover_from_fault(o[2], NULL));
    mcpwm_fault_event_callbacks_t none = {};
    note("%x %x", mcpwm_fault_register_event_callbacks(soft, &none, NULL), mcpwm_fault_register_event_callbacks(f[0], NULL, NULL));
    for (int i = 0; i < 5; i++) {
        note("%x", mcpwm_del_fault(f[i]));
    }
    note("%x", mcpwm_del_fault(NULL));
    for (int i = 0; i < 3; i++) {
        note_oper(i);
        note("%x", mcpwm_del_operator(o[i]));
    }
    note("%x %x %x", mcpwm_del_operator(NULL), mcpwm_del_timer(timer), mcpwm_del_timer(far));
    end("operators", operators_trace);
}

TEST_CASE("mcpwm generators and dead time", "[mcpwm]")
{
    begin();
    mcpwm_timer_handle_t timer = new_timer(0, 1000000, 1000, MCPWM_TIMER_COUNT_MODE_UP_DOWN, 0, 0);
    mcpwm_oper_handle_t oper = new_oper(0, 0, 0), other = new_oper(0, 0, 0);
    mcpwm_gen_handle_t g[] = {new_gen(oper, 4, 1), new_gen(oper, 5, 6)}, far = new_gen(other, 13, 0);
    TEST_ASSERT_NULL(new_gen(oper, 4, 0));
    mcpwm_cmpr_handle_t c[] = {new_cmpr(oper, 0, 5), new_cmpr(oper, 0, 2)};
    TEST_ASSERT_NULL(new_cmpr(oper, 0, 0));
    TEST_ASSERT_NULL(new_cmpr(other, 6, 0));
    TEST_ASSERT_NULL(new_cmpr(other, 1, 0));
    note("%x %x", mcpwm_new_generator(oper, NULL, g), mcpwm_new_comparator(NULL, NULL, c));
    note("%x", mcpwm_comparator_set_compare_value(c[0], 1));
    note("%x", mcpwm_generator_set_action_on_timer_event(g[0], MCPWM_GEN_TIMER_EVENT_ACTION(0, 0, 1)));
    note("%x", mcpwm_generator_set_actions_on_timer_event(g[0], MCPWM_GEN_TIMER_EVENT_ACTION(0, 0, 1), MCPWM_GEN_TIMER_EVENT_ACTION_END()));
    note("%x %x", mcpwm_operator_connect_timer(oper, timer), mcpwm_operator_connect_timer(other, timer));
    note("%x %x %x %x", mcpwm_comparator_set_compare_value(c[0], 500), mcpwm_comparator_set_compare_value(c[1], 77), mcpwm_comparator_set_compare_value(c[1], 501),
         mcpwm_comparator_set_compare_value(NULL, 0));
    note_oper(0);
    for (int i = 0; i < 2; i++) {
        for (int direction = 0; direction < 3; direction++) {
            for (int event = 0; event < 3; event++) {
                note("on timer %d %d: %x", direction, event, mcpwm_generator_set_action_on_timer_event(g[i], MCPWM_GEN_TIMER_EVENT_ACTION(direction, event, 3 - i)));
            }
            for (int k = 0; k < 2; k++) {
                note("on compare %d: %x", k, mcpwm_generator_set_action_on_compare_event(g[i], MCPWM_GEN_COMPARE_EVENT_ACTION(direction, c[k], 1 + k + i)));
                note("on brake %d: %x", k, mcpwm_generator_set_action_on_brake_event(g[i], MCPWM_GEN_BRAKE_EVENT_ACTION(direction, k, 1 + k + i)));
            }
            note_oper(0);
        }
    }
    note("%x", mcpwm_generator_set_action_on_compare_event(g[0], MCPWM_GEN_COMPARE_EVENT_ACTION(0, NULL, 1)));
    note("%x", mcpwm_generator_set_action_on_brake_event(g[0], MCPWM_GEN_BRAKE_EVENT_ACTION(0, 2, 1)));
    // Lists of none, one, two and many.
    note("%x", mcpwm_generator_set_actions_on_timer_event(g[0], MCPWM_GEN_TIMER_EVENT_ACTION_END()));
    note("%x", mcpwm_generator_set_actions_on_timer_event(g[0], MCPWM_GEN_TIMER_EVENT_ACTION(0, 0, 0), MCPWM_GEN_TIMER_EVENT_ACTION(1, 1, 0), MCPWM_GEN_TIMER_EVENT_ACTION_END()));
    note_oper(0);
    note("%x", mcpwm_generator_set_actions_on_timer_event(g[1], MCPWM_GEN_TIMER_EVENT_ACTION(0, 0, 1), MCPWM_GEN_TIMER_EVENT_ACTION(1, 1, 1), MCPWM_GEN_TIMER_EVENT_ACTION(0, 1, 3),
                                                          MCPWM_GEN_TIMER_EVENT_ACTION(1, 1, 2), MCPWM_GEN_TIMER_EVENT_ACTION_END()));
    note_oper(0);
    note("%x", mcpwm_generator_set_actions_on_compare_event(g[0], MCPWM_GEN_COMPARE_EVENT_ACTION_END()));
    note("%x", mcpwm_generator_set_actions_on_compare_event(g[0], MCPWM_GEN_COMPARE_EVENT_ACTION(0, c[0], 0), MCPWM_GEN_COMPARE_EVENT_ACTION(1, c[0], 1), MCPWM_GEN_COMPARE_EVENT_ACTION(0, c[1], 2),
                                                            MCPWM_GEN_COMPARE_EVENT_ACTION(1, c[1], 3), MCPWM_GEN_COMPARE_EVENT_ACTION_END()));
    note("%x", mcpwm_generator_set_actions_on_brake_event(g[1], MCPWM_GEN_BRAKE_EVENT_ACTION(0, 0, 0), MCPWM_GEN_BRAKE_EVENT_ACTION(1, 0, 1), MCPWM_GEN_BRAKE_EVENT_ACTION(0, 1, 2),
                                                          MCPWM_GEN_BRAKE_EVENT_ACTION(1, 1, 3), MCPWM_GEN_BRAKE_EVENT_ACTION_END()));
    note_oper(0);
    note("%x", mcpwm_generator_set_actions_on_timer_event(NULL, MCPWM_GEN_TIMER_EVENT_ACTION_END()));
    note("%x", mcpwm_generator_set_actions_on_compare_event(NULL, MCPWM_GEN_COMPARE_EVENT_ACTION_END()));
    note("%x", mcpwm_generator_set_actions_on_brake_event(NULL, MCPWM_GEN_BRAKE_EVENT_ACTION_END()));
    // Triggers: two for each operator.
    mcpwm_fault_handle_t f[] = {new_fault(0, 4, 0, 0), new_fault(0, 5, 0, 0)};
    mcpwm_sync_handle_t s = new_sync(0, 13, 0);
    note("%x", mcpwm_generator_set_action_on_fault_event(g[0], MCPWM_GEN_FAULT_EVENT_ACTION(0, f[1], 1)));
    note("%x", mcpwm_generator_set_action_on_sync_event(g[1], MCPWM_GEN_SYNC_EVENT_ACTION(1, s, 2)));
    note("%x", mcpwm_generator_set_action_on_sync_event(g[0], MCPWM_GEN_SYNC_EVENT_ACTION(1, s, 2)));
    note("%x", mcpwm_generator_set_action_on_fault_event(g[0], MCPWM_GEN_FAULT_EVENT_ACTION(0, f[0], 1)));
    note_oper(0);
    note("%x", mcpwm_generator_set_action_on_fault_event(far, MCPWM_GEN_FAULT_EVENT_ACTION(1, f[0], 1)));
    note("%x", mcpwm_generator_set_action_on_fault_event(far, MCPWM_GEN_FAULT_EVENT_ACTION(1, f[1], 3)));
    note("%x", mcpwm_generator_set_action_on_sync_event(far, MCPWM_GEN_SYNC_EVENT_ACTION(1, s, 2)));
    note_oper(1);
    for (int i = 0; i < 2; i++) {
        for (int hold = 0; hold < 2; hold++) {
            for (int level = -1; level < 3; level++) {
                note("force %d %d: %x %04x", level, hold, mcpwm_generator_set_force_level(g[i], level, hold), MCPWM0.operators[0].gen_force.val);
            }
            note("%x", mcpwm_generator_set_force_level(g[i], -1, hold));
        }
    }
    for (int i = 0; i < 32; i++) {
        mcpwm_dead_time_config_t dead = {.posedge_delay_ticks = i & 1 ? 100 + i : 0, .negedge_delay_ticks = i & 2 ? 200 + i : 0, .flags.invert_output = i >> 2 & 1};
        note("dead time %d: %x", i, mcpwm_generator_set_dead_time(g[i >> 3 & 1], g[i >> 4], &dead));
        note("  %05x %04x %04x", MCPWM0.operators[0].dt_cfg.val, MCPWM0.operators[0].dt_fed_cfg.val, MCPWM0.operators[0].dt_red_cfg.val);
    }
    mcpwm_dead_time_config_t dead = {.posedge_delay_ticks = 65536}, both = {.posedge_delay_ticks = 1, .negedge_delay_ticks = 1};
    note("%x %x %x", mcpwm_generator_set_dead_time(g[0], g[1], &dead), mcpwm_generator_set_dead_time(g[0], far, &dead), mcpwm_generator_set_dead_time(g[0], NULL, &dead));
    note("%x %x", mcpwm_generator_set_dead_time(g[0], g[0], &both), mcpwm_generator_set_dead_time(g[1], g[1], &both));
    note("in use %x", mcpwm_del_operator(oper));
    for (int i = 0; i < 2; i++) {
        note("%x %x %x", mcpwm_del_generator(g[i]), mcpwm_del_comparator(c[i]), mcpwm_del_fault(f[i]));
    }
    note("%x %x %x", mcpwm_del_generator(NULL), mcpwm_del_comparator(NULL), mcpwm_del_generator(far));
    note("%x %x %x %x", mcpwm_del_sync_src(s), mcpwm_del_operator(other), mcpwm_del_operator(oper), mcpwm_del_timer(timer));
    end("generators", generators_trace);
}

TEST_CASE("mcpwm capture", "[mcpwm]")
{
    begin();
    mcpwm_cap_timer_handle_t timer = NULL, second = NULL;
    mcpwm_capture_timer_config_t c = {.group_id = 0}, asks = {.group_id = 1, .resolution_hz = 1000000}, clock = {.group_id = 1, .clk_src = 6}, sleeps = {.group_id = 1, .flags.allow_pd = 1}, group = {.group_id = 2};
    note("%x %x %x", mcpwm_new_capture_timer(&c, &timer), mcpwm_new_capture_timer(&c, &second), mcpwm_new_capture_timer(NULL, &second));
    note("%x %x %x", mcpwm_new_capture_timer(&clock, &second), mcpwm_new_capture_timer(&sleeps, &second), mcpwm_new_capture_timer(&group, &second));
    note("%x", mcpwm_new_capture_timer(&asks, &second));
    note("%x", mcpwm_del_capture_timer(second));
    uint32_t hz = 0;
    note("%x %lu %x", mcpwm_capture_timer_get_resolution(timer, &hz), hz, mcpwm_capture_timer_get_resolution(NULL, &hz));
    note("%x %x %x %x", mcpwm_capture_timer_start(timer), mcpwm_capture_timer_stop(timer), mcpwm_capture_timer_disable(timer), mcpwm_capture_timer_enable(timer));
    note("%x %x %x %x", mcpwm_capture_timer_enable(timer), mcpwm_del_capture_timer(timer), mcpwm_capture_timer_start(NULL), mcpwm_capture_timer_start(timer));
    note("%x %x", MCPWM0.cap_timer_cfg.val, mcpwm_capture_timer_stop(timer));

    mcpwm_cap_channel_handle_t ch[3] = {}, more = NULL;
    static const mcpwm_capture_channel_config_t channels[] = {
        {.gpio_num = 4, .prescale = 1, .flags.pos_edge = 1, .flags.pull_up = 1},
        {.gpio_num = 5, .prescale = 256, .flags.neg_edge = 1, .flags.pull_down = 1, .flags.invert_cap_signal = 1},
        {.gpio_num = -1, .prescale = 2, .flags.neg_edge = 1, .flags.pos_edge = 1},
        {.gpio_num = 4, .prescale = 257}, {.gpio_num = 4, .prescale = 0}, {.gpio_num = 4, .prescale = 1, .intr_priority = 4}
    };
    for (int i = 0; i < 3; i++) {
        note("channel %d: %x %x", i, mcpwm_new_capture_channel(timer, &channels[i], &ch[i]), MCPWM0.cap_chn_cfg[i].val);
    }
    note("%x %x", mcpwm_new_capture_channel(timer, &channels[0], &more), mcpwm_new_capture_channel(NULL, &channels[0], &more));
    for (int i = 3; i < 6; i++) {
        note("%x", mcpwm_new_capture_channel(timer, &channels[i], &more));
    }
    mcpwm_capture_event_callbacks_t none = {};
    note("%x %x", mcpwm_capture_channel_disable(ch[2]), mcpwm_capture_channel_trigger_soft_catch(ch[2]));
    note("%x %x", mcpwm_capture_channel_enable(ch[2]), MCPWM0.cap_chn_cfg[2].val);
    note("%x %x %x", mcpwm_capture_channel_enable(ch[2]), mcpwm_del_capture_channel(ch[2]), mcpwm_capture_channel_register_event_callbacks(ch[2], &none, NULL));
    note("%x %x", mcpwm_capture_channel_trigger_soft_catch(ch[2]), mcpwm_capture_channel_trigger_soft_catch(NULL));
    note("%x %x", mcpwm_capture_channel_disable(ch[2]), MCPWM0.cap_chn_cfg[2].val);
    note("%x %x", mcpwm_capture_channel_register_event_callbacks(ch[2], NULL, NULL), mcpwm_capture_channel_enable(NULL));

    mcpwm_timer_handle_t pwm = new_timer(0, 1000000, 100, 1, 0, 0);
    mcpwm_sync_handle_t soft = NULL, elsewhere = new_sync(1, 5, 0);
    static const mcpwm_soft_sync_config_t soft_config = {};
    note("%x", mcpwm_new_soft_sync_src(&soft_config, &soft));
    mcpwm_sync_handle_t sources[] = {soft, timer_sync(pwm, 0, false), new_sync(0, 13, 0), elsewhere, NULL};
    for (int i = 0; i < 5; i++) {
        mcpwm_capture_timer_sync_phase_config_t phase = {.sync_src = sources[i], .count_value = 0x80000000 + i, .direction = MCPWM_TIMER_DIRECTION_UP};
        note("phase %d: %x", i, mcpwm_capture_timer_set_phase_on_sync(timer, &phase));
        note("  %x %x", MCPWM0.cap_timer_cfg.val, MCPWM0.cap_timer_phase.val);
        phase.direction = MCPWM_TIMER_DIRECTION_DOWN;
        note("down %x %x", mcpwm_capture_timer_set_phase_on_sync(timer, &phase), mcpwm_capture_timer_set_phase_on_sync(NULL, &phase));
    }
    note("soft %x", mcpwm_soft_sync_activate(soft));
    for (int i = 0; i < 4; i++) {
        note("%x", mcpwm_del_sync_src(sources[i]));
    }
    note("in use %x %x", mcpwm_capture_timer_disable(timer), mcpwm_del_capture_timer(timer));
    for (int i = 0; i < 3; i++) {
        note("%x", mcpwm_del_capture_channel(ch[i]));
    }
    note("%x %x %x %x", mcpwm_del_capture_channel(NULL), mcpwm_del_timer(pwm), mcpwm_del_capture_timer(timer), mcpwm_del_capture_timer(NULL));
    end("capture", capture_trace);
}

static volatile int s_events[8];
static volatile uint32_t s_ticks;

static bool on_timer(mcpwm_timer_handle_t timer, const mcpwm_timer_event_data_t *event, void *user)
{
    s_events[(int)user]++;
    return false;
}

static bool on_compare(mcpwm_cmpr_handle_t cmpr, const mcpwm_compare_event_data_t *event, void *user)
{
    s_events[(int)user]++;
    s_ticks = event->compare_ticks;
    return false;
}

static bool on_brake(mcpwm_oper_handle_t oper, const mcpwm_brake_event_data_t *event, void *user)
{
    s_events[(int)user]++;
    return false;
}

static bool on_fault(mcpwm_fault_handle_t fault, const mcpwm_fault_event_data_t *event, void *user)
{
    s_events[(int)user]++;
    return false;
}

static bool on_capture(mcpwm_cap_channel_handle_t channel, const mcpwm_capture_event_data_t *event, void *user)
{
    s_events[(int)user]++;
    return false;
}

static void note_events(const char *when)
{
    note("%s: enabled %08x, events %d %d %d %d %d %d", when, MCPWM0.int_ena.val, s_events[0], s_events[1], s_events[2], s_events[3], s_events[4], s_events[5]);
    memset((void *)s_events, 0, sizeof(s_events));
}

TEST_CASE("mcpwm events reach their callbacks, and no others", "[mcpwm]")
{
    begin();
    mcpwm_timer_handle_t other = new_timer(0, 1000000, 1000, 1, 0, 0), timer = new_timer(0, 1000000, 1000, 1, 0, 0);
    mcpwm_oper_handle_t first = new_oper(0, 0, 0), oper = new_oper(0, 0, 0);
    mcpwm_cmpr_handle_t c[] = {new_cmpr(oper, 0, 0), new_cmpr(oper, 0, 0)};
    mcpwm_fault_handle_t f[] = {new_fault(0, 4, 0, 1), new_fault(0, 5, 0, 1)}, soft = NULL;
    static const mcpwm_soft_fault_config_t soft_config = {};
    note("%x %x", mcpwm_new_soft_fault(&soft_config, &soft), mcpwm_operator_connect_timer(oper, timer));
    note("%x %x", mcpwm_comparator_set_compare_value(c[0], 300), mcpwm_comparator_set_compare_value(c[1], 700));
    mcpwm_cap_timer_handle_t capture = NULL;
    mcpwm_cap_channel_handle_t unused = NULL, channel = NULL;
    mcpwm_capture_timer_config_t capture_config = {.group_id = 0};
    mcpwm_capture_channel_config_t channel_config = {.gpio_num = -1, .prescale = 1, .flags.pos_edge = 1};
    note("%x", mcpwm_new_capture_timer(&capture_config, &capture));
    note("%x %x", mcpwm_new_capture_channel(capture, &channel_config, &unused), mcpwm_new_capture_channel(capture, &channel_config, &channel));
    memset((void *)s_events, 0, sizeof(s_events));

    mcpwm_timer_event_callbacks_t on_t = {.on_empty = on_timer, .on_full = on_timer};
    note("%x", mcpwm_timer_register_event_callbacks(timer, &on_t, (void *)0));
    note_events("timer");
    mcpwm_comparator_event_callbacks_t on_c = {.on_reach = on_compare};
    note("%x", mcpwm_comparator_register_event_callbacks(c[1], &on_c, (void *)1));
    note_events("comparator");
    mcpwm_operator_event_callbacks_t on_o = {.on_brake_ost = on_brake};
    note("%x", mcpwm_operator_register_event_callbacks(oper, &on_o, (void *)2));
    note_events("operator");
    mcpwm_fault_event_callbacks_t on_f = {.on_fault_enter = on_fault, .on_fault_exit = on_fault};
    note("%x", mcpwm_fault_register_event_callbacks(f[1], &on_f, (void *)3));
    note_events("fault");
    mcpwm_capture_event_callbacks_t on_ch = {.on_cap = on_capture};
    note("%x", mcpwm_capture_channel_register_event_callbacks(channel, &on_ch, (void *)4));
    note_events("capture");

    // Ten periods of 1 ms: the count of each event is within one of ten.
    note("%x %x", mcpwm_timer_enable(timer), mcpwm_timer_start_stop(timer, MCPWM_TIMER_START_NO_STOP));
    vTaskDelay(10);
    note("%x", mcpwm_timer_start_stop(timer, MCPWM_TIMER_STOP_EMPTY));
    vTaskDelay(3);
    note("timer %d, compare %d at %lu", abs(s_events[0] - 20) < 5, abs(s_events[1] - 10) < 3, s_ticks);
    memset((void *)s_events, 0, sizeof(s_events));

    mcpwm_brake_config_t brake = {.fault = soft, .brake_mode = MCPWM_OPER_BRAKE_MODE_OST};
    note("%x", mcpwm_operator_set_brake_on_fault(oper, &brake));
    note("%x %x", mcpwm_soft_fault_activate(soft), mcpwm_soft_fault_activate(soft));
    vTaskDelay(1);
    note_events("brake");
    note("%x", mcpwm_operator_recover_from_fault(oper, soft));
    gpio_set_direction(5, GPIO_MODE_INPUT_OUTPUT);
    gpio_set_level(5, 1);
    vTaskDelay(1);
    note_events("fault");
    gpio_set_level(5, 0);
    vTaskDelay(1);
    note_events("no fault");
    note("%x %x", mcpwm_capture_timer_enable(capture), mcpwm_capture_timer_start(capture));
    note("%x %x", mcpwm_capture_channel_enable(channel), mcpwm_capture_channel_trigger_soft_catch(channel));
    vTaskDelay(1);
    note_events("catch");

    on_c.on_reach = NULL;
    on_f.on_fault_enter = NULL;
    note("%x %x", mcpwm_comparator_register_event_callbacks(c[1], &on_c, NULL), mcpwm_fault_register_event_callbacks(f[1], &on_f, NULL));
    note_events("fewer");
    note("%x %x %x", mcpwm_capture_channel_disable(channel), mcpwm_del_capture_channel(channel), mcpwm_del_capture_channel(unused));
    note("%x %x", mcpwm_capture_timer_stop(capture), mcpwm_capture_timer_disable(capture));
    note("%x", mcpwm_del_capture_timer(capture));
    note("%x %x %x", mcpwm_del_fault(f[0]), mcpwm_del_fault(f[1]), mcpwm_del_fault(soft));
    note("%x %x", mcpwm_del_comparator(c[0]), mcpwm_del_comparator(c[1]));
    note("%x %x", mcpwm_del_operator(first), mcpwm_del_operator(oper));
    note("%x", mcpwm_timer_disable(timer));
    note_events("almost none");
    note("%x %x", mcpwm_del_timer(timer), mcpwm_del_timer(other));
    end("events", events_trace);
}

void setUp(void) {}
void tearDown(void) {}

void app_main(void)
{
    unity_run_menu();
}
