/* C's definitions of the wk_win_ hooks: strong, so the linker takes them over Blood's weak ones. */
#include "esp_attr.h"
#include "hooks.h"

int8_t wk_win_narrow(uint8_t a, int8_t b, uint16_t c, int16_t d, bool e, int8_t f, uint8_t g, int16_t h) { return narrow(2, a, b, c, d, e, f, g, h); }
uint8_t wk_win_byte(uint32_t x) { return 200 + (x & 1); }
int16_t wk_win_half(int32_t x) { return x * 2; }
bool wk_win_flag(uint32_t x) { return x > 1000; }
uint64_t wk_win_wide(uint32_t a, uint64_t b, float c, double d, int64_t e, uint32_t f) { return wide(2, a, b, c, d, e, f); }
float wk_win_f32(float x) { return x * 8; }
double wk_win_f64(double x) { return x * 8; }
void wk_win_outs(uint32_t *a, bool *b, int64_t *c, color_t *d, uint8_t *e) { *a *= 2; *b = *a == 80; *c *= 2; *d = *d == RED ? BLUE : RED; *e *= 2; }
color_t wk_win_color(color_t c) { return c == RED ? BLUE : RED; }
pair_t wk_win_records(const pair_t *p, wide_t *q, pair_t r, big_t s)
{
    q->at += 70; q->n *= 2; q->on = q->n == 12;
    return (pair_t) { p->a * 1000 + r.b, s.words[0] * 10 + s.words[8] };
}
big_t wk_win_big(uint32_t x) { big_t b; for (int i = 0; i < 9; i++) { b.words[i] = x * 10 + i; } return b; }
rgb_t wk_win_rgb(rgb_t c) { return (rgb_t) { c.r * 10, c.g * 10, c.b * 10 }; }
meters_t wk_win_meters(meters_t m) { return m * 8; }
shape_t wk_win_shape(shape_t a, const shape_t *b)
{
    if (a.tag == LINE && b->tag == DOT) { return (shape_t) { .tag = LINE, .line.to = { a.line.to.a * 10, a.line.to.b * 10 } }; }
    if (a.tag == DISC && b->tag == LINE) { return (shape_t) { .tag = DISC, .disc.r = a.disc.r * 10 + b->line.to.a }; }
    return (shape_t) { .tag = DOT };
}
word_t wk_win_union(word_t w) { return (word_t) { .bytes = { w.bytes[0] * 2, 1 } }; }
uint32_t wk_win_slices(const uint8_t *a, size_t a_len, uint32_t *b, size_t b_len, const uint16_t *c, size_t c_len)
{
    for (size_t i = 0; i < b_len; i++) { b[i] *= 10; }
    return a[a_len - 1] * 1000 + a_len * 100 + b_len * 10 + c_len;
}
const uint32_t *wk_win_handles(const uint32_t *p, const uint32_t *q, const uint32_t *r) { return r == NULL && p != NULL ? q : NULL; }
void wk_win_cell(const uint32_t **p) { *p += 1; }
ssize_t wk_win_sizes(unsigned long a, size_t b, long c) { return (ssize_t)(b - a) - c; }
uint32_t wk_win_maybe(const pair_t *p, const pair_t *q) { return (p ? p->b : 7) * 100 + (q ? q->a : 9); }
uint32_t wk_win_needy(uint32_t x) { return x + 7; }
uint32_t IRAM_ATTR wk_win_iram(uint32_t x) { return x ^ 2; }

static uint32_t s_count;
uint32_t wk_win_count(void) { return ++s_count; }
static uint32_t s_rare;
uint32_t wk_win_rare(void) { return ++s_rare; }
void wk_win_fill(pair_t *p) { p->a = 8; p->b = 9; }
void wk_win_stop(void) { }
