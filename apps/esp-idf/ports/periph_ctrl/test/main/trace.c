#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "esp_log.h"
#include "esp_rom_crc.h"
#include "esp_rom_sys.h"
#include "unity.h"
#include "trace.h"

jmp_buf way_out;
volatile bool catching;
void (*change_line)(char *line, unsigned room);

void get_out(const char *how)
{
    note("%s", how);
    longjmp(way_out, 1);
}

void __real_abort(void);
void __wrap_abort(void)
{
    if (catching) {
        get_out("abort");
    }
    __real_abort();
}

void __real___assert_func(const char *file, int line, const char *func, const char *expr);
void __wrap___assert_func(const char *file, int line, const char *func, const char *expr)
{
    if (catching) {
        note("assert %s:%d %s: %s", file ? file : "-", line, func ? func : "-", expr ? expr : "-");
        longjmp(way_out, 1);
    }
    __real___assert_func(file, line, func, expr);
}

static char s_trace[32768];
static size_t s_used;

static void add(const char *text)
{
    char line[400];
    if (change_line) {
        strlcpy(line, text, sizeof(line));
        change_line(line, sizeof(line));
        text = line;
    }
    size_t n = strlen(text);
    TEST_ASSERT_LESS_THAN(sizeof(s_trace), s_used + n + 1);
    memcpy(s_trace + s_used, text, n + 1);
    s_used += n;
}

void note(const char *format, ...)
{
    char line[256];
    va_list args;
    va_start(args, format);
    vsnprintf(line, sizeof(line) - 1, format, args);
    va_end(args);
    strcat(line, "\n");
    add(line);
}

// A log line without its time.
static void add_line(const char *line)
{
    char out[320], *to = out;
    for (const char *p = line; *p; p++) {
        if (*p == '(' && p < line + 12 && strchr(p, ')')) {
            p = strchr(p, ')') + 1;
        } else if (*p != '\033') {
            *to++ = *p;
        }
    }
    *to = 0;
    add(out);
}

static int note_log(const char *format, va_list args)
{
    char line[320];
    int n = vsnprintf(line, sizeof(line), format, args);
    add_line(line);
    return n;
}

// The lines printed through the ROM, a character at a time.
static char s_early[320];
static size_t s_early_used;
static void note_early(char c)
{
    if (c != '\r' && s_early_used < sizeof(s_early) - 1) {
        s_early[s_early_used++] = c;
    }
    if (c == '\n') {
        s_early[s_early_used] = 0;
        s_early_used = 0;
        add_line(s_early);
    }
}

static vprintf_like_t s_before;

void begin(void)
{
    s_used = 0;
    s_trace[0] = 0;
    esp_log_level_set("*", ESP_LOG_DEBUG);
    s_before = esp_log_set_vprintf(note_log);
    esp_rom_install_channel_putc(1, note_early);
}

void finish(const char *name, uint32_t want)
{
    esp_log_set_vprintf(s_before);
    esp_rom_install_uart_printf();
    esp_log_level_set("*", ESP_LOG_INFO);
    uint32_t sum = esp_rom_crc32_le(0, (const uint8_t *)s_trace, s_used);
    if (sum != want) {
        printf("TRACE %s\n%sEND %s 0x%08lx\n", name, s_trace, name, sum);
        TEST_FAIL_MESSAGE("the trace differs");
    }
}
