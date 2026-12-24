/* C's own declarations of the hooks in ../blood/hooks.blood, each name once for the default C leaves be and
 * once for the one replaced.c defines. */
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>

typedef uint8_t color_t;
enum { RED, GREEN, BLUE };
typedef struct { uint32_t a, b; } pair_t;
typedef struct { uint64_t at; uint16_t n; bool on; } wide_t;
typedef struct { uint32_t words[9]; } big_t;
typedef struct { uint8_t r, g, b; } rgb_t;
typedef float meters_t;
typedef struct { uint32_t tag; union { struct { pair_t to; } line; struct { float r; } disc; }; } shape_t;
enum { DOT, LINE, DISC };
typedef union { uint32_t all; uint8_t bytes[4]; } word_t;

#define HOOK(result, name, ...) result wk_def_##name(__VA_ARGS__); result wk_win_##name(__VA_ARGS__)
HOOK(int8_t, narrow, uint8_t a, int8_t b, uint16_t c, int16_t d, bool e, int8_t f, uint8_t g, int16_t h);
HOOK(uint8_t, byte, uint32_t x);
HOOK(int16_t, half, int32_t x);
HOOK(bool, flag, uint32_t x);
HOOK(uint64_t, wide, uint32_t a, uint64_t b, float c, double d, int64_t e, uint32_t f);
HOOK(float, f32, float x);
HOOK(double, f64, double x);
HOOK(void, outs, uint32_t *a, bool *b, int64_t *c, color_t *d, uint8_t *e);
HOOK(color_t, color, color_t c);
HOOK(pair_t, records, const pair_t *p, wide_t *q, pair_t r, big_t s);
HOOK(big_t, big, uint32_t x);
HOOK(rgb_t, rgb, rgb_t c);
HOOK(meters_t, meters, meters_t m);
HOOK(shape_t, shape, shape_t a, const shape_t *b);
HOOK(word_t, union, word_t w);
HOOK(uint32_t, slices, const uint8_t *a, size_t a_len, uint32_t *b, size_t b_len, const uint16_t *c, size_t c_len);
HOOK(const uint32_t *, handles, const uint32_t *p, const uint32_t *q, const uint32_t *r);
HOOK(void, cell, const uint32_t **p);
HOOK(ssize_t, sizes, unsigned long a, size_t b, long c);
HOOK(uint32_t, maybe, const pair_t *p, const pair_t *q);
HOOK(uint32_t, needy, uint32_t x);
HOOK(uint32_t, iram, uint32_t x);
uint32_t wk_win_count(void), wk_win_rare(void);
void wk_win_fill(pair_t *p);
void wk_win_stop(void);
uint32_t wk_def_sum(uint32_t n);
uint32_t wk_win_pulled(void), wk_def_unpulled(void), wk_twin_strong(void), wk_twin_weak(void);

/* What each side folds its arguments into: the defaults begin at 1, C's at 2. */
static inline uint64_t fold(uint64_t h, int64_t v) { return h * 31 + (uint64_t)v; }
static inline int8_t narrow(uint64_t m, uint8_t a, int8_t b, uint16_t c, int16_t d, bool e, int8_t f, uint8_t g, int16_t h)
{
    return (int8_t)fold(fold(fold(fold(fold(fold(fold(fold(m, a), b), c), d), e), f), g), h);
}
static inline uint64_t wide(uint64_t m, uint32_t a, uint64_t b, float c, double d, int64_t e, uint32_t f)
{
    return fold(fold(fold(fold(fold(fold(m, a), b), (int64_t)c), (int64_t)d), e), f);
}
