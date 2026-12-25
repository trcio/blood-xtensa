/* The ESP32's hashing, AES and long-number hardware through mbedTLS: every function of the ports, with odd lengths, places and orders, and what they cost. */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aes/esp_aes.h"
#include "bignum_impl.h"
#include "esp_cpu.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "driver/gptimer.h"
#include "esp_random.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "mbedtls/aes.h"
#include "mbedtls/bignum.h"
#include "mbedtls/ecdsa.h"
#include "mbedtls/entropy.h"
#include "mbedtls/gcm.h"
#include "mbedtls/pk.h"
#include "mbedtls/rsa.h"
#include "mbedtls/sha1.h"
#include "mbedtls/sha256.h"
#include "mbedtls/sha512.h"
#include "mbedtls/timing.h"
#include "sha/sha_parallel_engine.h"

static void say(const char *format, ...)
{
    va_list list;
    va_start(list, format);
    printf("= ");
    vprintf(format, list);
    printf("\n");
    va_end(list);
}
#define NOTE(format, ...) printf("# " format "\n", ##__VA_ARGS__)
static uint32_t crc(uint32_t c, const void *data, size_t bytes)
{
    c = ~c;
    for (const uint8_t *p = data; bytes--; p++) { c ^= *p; for (int i = 0; i < 8; i++) c = c >> 1 ^ (c & 1 ? 0xEDB88320 : 0); }
    return ~c;
}
static uint32_t dice = 1;
static uint32_t roll(uint32_t most) { dice = dice * 1664525 + 1013904223; return (dice >> 8) % most; }
static int noise(void *context, unsigned char *out, size_t bytes) { while (bytes--) *out++ = roll(256); return 0; }

static int fails_at, allocations;
static TaskHandle_t starved;
void *__real_heap_caps_calloc(size_t n, size_t bytes, uint32_t caps);
void *__wrap_heap_caps_calloc(size_t n, size_t bytes, uint32_t caps)
{
    if (starved && starved == xTaskGetCurrentTaskHandle() && ++allocations == fails_at) return NULL;
    return __real_heap_caps_calloc(n, bytes, caps);
}

static uint8_t in[4200], out[4200], back[4200];

/* Hashes. */

union any { mbedtls_sha1_context one; mbedtls_sha256_context two; mbedtls_sha512_context five; };
static void begin(int kind, union any *c) { if (kind == 0) { mbedtls_sha1_init(&c->one); mbedtls_sha1_starts(&c->one); } else if (kind < 3) { mbedtls_sha256_init(&c->two); mbedtls_sha256_starts(&c->two, kind == 1); } else { mbedtls_sha512_init(&c->five); mbedtls_sha512_starts(&c->five, kind == 3); } }
static int update(int kind, union any *c, const void *p, size_t n) { return kind == 0 ? mbedtls_sha1_update(&c->one, p, n) : kind < 3 ? mbedtls_sha256_update(&c->two, p, n) : mbedtls_sha512_update(&c->five, p, n); }
static int finish(int kind, union any *c, uint8_t *o) { return kind == 0 ? mbedtls_sha1_finish(&c->one, o) : kind < 3 ? mbedtls_sha256_finish(&c->two, o) : mbedtls_sha512_finish(&c->five, o); }
/* Whoever frees a context leaves nothing of a key or a message in it. */
static void look_wiped(const char *what, const void *at, size_t bytes)
{
    for (size_t i = 0; i < bytes; i++) if (((const uint8_t *)at)[i]) { say("%s: byte %d is still there", what, (int)i); return; }
}
static void end(int kind, union any *c)
{
    if (kind == 0) mbedtls_sha1_free(&c->one); else if (kind < 3) mbedtls_sha256_free(&c->two); else mbedtls_sha512_free(&c->five);
    look_wiped("hash", c, kind == 0 ? sizeof(c->one) : kind < 3 ? sizeof(c->two) : sizeof(c->five));
}
static void clone(int kind, union any *to, const union any *from) { if (kind == 0) mbedtls_sha1_clone(&to->one, &from->one); else if (kind < 3) mbedtls_sha256_clone(&to->two, &from->two); else mbedtls_sha512_clone(&to->five, &from->five); }
static int mode(int kind, const union any *c) { return kind == 0 ? c->one.mode : kind < 3 ? c->two.mode : c->five.mode; }
static const char *names[] = { "SHA-1", "SHA-224", "SHA-256", "SHA-384", "SHA-512" };
static const int sizes[] = { 20, 28, 32, 48, 64 };
static const esp_sha_type engines[] = { SHA1, SHA2_256, SHA2_256, SHA2_384, SHA2_512 };

static void hashes(void)
{
    uint8_t o[64], p[64];
    for (int software = 0; software < 2; software++) for (int kind = 0; kind < 5; kind++) {
        if (software) esp_sha_lock_engine(engines[kind]);
        uint32_t all = 0;
        for (int n = 0; n < 400; n++) {
            union any c, d;
            begin(kind, &c);
            int answers = 0, shift = roll(8), done = 0, half = roll(n + 1);
            while (done < n) {
                int part = roll(4) ? roll(150) : 0;
                if (part > n - done) part = n - done;
                answers |= update(kind, &c, in + shift + done, part);
                done += part;
            }
            all = crc(all, &(int){ mode(kind, &c) }, 4);
            clone(kind, &d, &c);
            all = crc(all, &(int){ mode(kind, &d) }, 4);
            answers |= update(kind, &d, in, half) | finish(kind, &c, o) | finish(kind, &d, p);
            all = crc(crc(crc(all, o, sizes[kind]), p, sizes[kind]), &answers, 4);
            all = crc(all, &(int){ mode(kind, &c) }, 4);
            end(kind, &c); end(kind, &d);
            for (int i = 0; i < sizeof(c); i++) if (((uint8_t *)&c)[i] && i < (kind == 0 ? sizeof(c.one) : kind < 3 ? sizeof(c.two) : sizeof(c.five))) { say("not wiped"); break; }
        }
        say("%s in %s: %08lx", names[kind], software ? "software" : "hardware", (long)all);
        /* The totals run over 32 bits. */
        union any c;
        begin(kind, &c);
        if (kind == 0) c.one.total[0] = 0xFFFFFF80; else if (kind < 3) c.two.total[0] = 0xFFFFFF80; else c.five.total[0] = 0xFFFFFFFFFFFFFF80;
        update(kind, &c, in, 333);
        finish(kind, &c, o);
        say("%s, long: %08lx", names[kind], (long)crc(0, o, sizes[kind]));
        /* Started again half way, and one block by itself. */
        begin(kind, &c); update(kind, &c, in, 200);
        if (kind == 0) mbedtls_sha1_starts(&c.one); else if (kind < 3) mbedtls_sha256_starts(&c.two, kind == 1); else mbedtls_sha512_starts(&c.five, kind == 3);
        if (kind == 0) { mbedtls_internal_sha1_process(&c.one, in + 1); memcpy(o, c.one.state, 20); } else if (kind < 3) { mbedtls_internal_sha256_process(&c.two, in + 1); memcpy(o, c.two.state, 32); } else { mbedtls_internal_sha512_process(&c.five, in + 1); memcpy(o, c.five.state, 64); }
        say("%s, a block: %08lx", names[kind], (long)crc(0, o, sizes[kind]));
        end(kind, &c);
        if (software) esp_sha_unlock_engine(engines[kind]);
    }
    for (int kind = 0; kind < 5; kind++) { if (kind != 1) { esp_sha(engines[kind], in, 777, o); say("esp_sha %d: %08lx", kind, (long)crc(0, o, sizes[kind])); } }
    for (int kind = 0; kind < 3; kind++) {
        bool first = esp_sha_try_lock_engine(kind), second = esp_sha_try_lock_engine(kind);
        esp_sha_unlock_engine(kind);
        bool third = esp_sha_try_lock_engine(kind);
        esp_sha_unlock_engine(kind);
        say("engine %d: %d %d %d", kind, first, second, third);
    }
    mbedtls_sha1_free(NULL); mbedtls_sha256_free(NULL); mbedtls_sha512_free(NULL);
}

/* AES. */

static int aes(int which, esp_aes_context *c, int way, size_t n, uint8_t *iv, size_t *offset, uint8_t *stream, const uint8_t *i, uint8_t *o)
{
    switch (which) {
    case 0: return esp_aes_crypt_cbc(c, way, n, iv, i, o);
    case 1: return esp_aes_crypt_cfb128(c, way, n, offset, iv, i, o);
    case 2: return esp_aes_crypt_cfb8(c, way, n, iv, i, o);
    case 3: return esp_aes_crypt_ctr(c, n, offset, iv, stream, i, o);
    case 4: return esp_aes_crypt_ofb(c, n, offset, iv, i, o);
    default: return esp_aes_crypt_ecb(c, way, i, o);
    }
}
static const char *modes[] = { "CBC", "CFB128", "CFB8", "CTR", "OFB", "ECB" };

static void ciphers(void)
{
    uint8_t key[32], iv[20], iv2[20], stream[20], stream2[20];
    esp_aes_context c;
    for (int which = 0; which < 6; which++) for (int bits = 128; bits <= 256; bits += 64) {
        uint32_t all = 0;
        int wrong = 0;
        esp_aes_init(&c);
        noise(NULL, key, 32);
        int set = esp_aes_setkey(&c, key, bits);
        for (int n = 0; n < 300; n++) {
            int a = roll(4), b = roll(3) ? a : roll(4), s = roll(4), in_place = roll(4) == 0;
            size_t offset = 0, offset2 = 0;
            noise(NULL, iv, 20); memcpy(iv2, iv, 20); memset(stream, 0, 20); memset(stream2, 0, 20);
            if (which == 3 && roll(2)) { memset(iv + s + 10, 255, 6); memset(iv2 + s + 10, 255, 6); }
            memset(out, 0x55, 400);
            uint8_t *o = in_place ? out + a : out + b;
            const uint8_t *i = in + a;
            if (in_place) { memcpy(o, i, 330); i = o; }
            int answers = 0, done = 0;
            if (which == 0 || which == 5) { answers = aes(which, &c, ESP_AES_ENCRYPT, which == 5 ? 16 : n & ~15, iv + s, &offset, stream + s, i, o); done = which == 5 ? 16 : n & ~15; }
            else while (done < n) { int part = 1 + roll(70); if (part > n - done) part = n - done; answers |= aes(which, &c, ESP_AES_ENCRYPT, part, iv + s, &offset, stream + s, i + done, o + done); done += part; }
            all = crc(crc(crc(crc(all, out, 400), iv, 20), &offset, 4), &answers, 4);
            answers = aes(which, &c, ESP_AES_DECRYPT, done, iv2 + s, &offset2, stream2 + s, o, back);
            if (answers || memcmp(back, in + a, done)) wrong++;
            all = crc(crc(all, iv2, 20), &offset2, 4);
        }
        say("%s, %d bits: %d, %08lx, %d wrong", modes[which], bits, set, (long)all, wrong);
        esp_aes_free(&c);
        look_wiped("AES", &c, sizeof(c));
    }
    size_t offset = 0, far = 16;
    for (int bits = 0; bits <= 320; bits += 32) { esp_aes_init(&c); int set = esp_aes_setkey(&c, key, bits); say("key of %d bits: -%x, %d", bits, -set, c.key_bytes); }
    esp_aes_init(&c);
    memset(out, 1, 16);
    for (int which = 0; which < 6; which++) say("%s without a key: -%x", modes[which], -aes(which, &c, 1, 16, iv, &offset, stream, in, out));
    /* CBC takes whole blocks and nothing else. */
    esp_aes_setkey(&c, key, 128);
    int taken = 0, refused = 0;
    for (int n = 0; n <= 64; n++) { memset(out, 1, 80); int answer = esp_aes_crypt_cbc(&c, 1, n, iv, in, out); if (answer == 0) taken++; else if (answer == -0x22 && out[0] == 1) refused++; }
    say("CBC of 0 to 64 bytes: %d taken, %d refused, nothing written", taken, refused);
    esp_aes_init(&c);
    c.key_bytes = 5;
    for (int which = 0; which < 6; which++) say("%s with half a key: -%x", modes[which], -aes(which, &c, 1, 16, iv, &offset, stream, in, out));
    esp_aes_setkey(&c, key, 128);
    for (int which = 0; which < 6; which++) for (int missing = 0; missing < 7; missing++)
        say("%s without %d: -%x", modes[which], missing, -aes(which, missing == 0 ? NULL : &c, 1, 16, missing == 1 ? NULL : iv, missing == 2 ? NULL : &offset, missing == 3 ? NULL : stream, missing == 4 ? NULL : in, missing == 5 ? NULL : out));
    say("CBC of 17: -%x, OFB from 16: -%x", -esp_aes_crypt_cbc(&c, 1, 17, iv, in, out), -esp_aes_crypt_ofb(&c, 16, &far, iv, in, out));
    say("block: %d %d", esp_internal_aes_encrypt(&c, in, out), esp_internal_aes_decrypt(&c, out, back));
    say("block: %d, %08lx", memcmp(in, back, 16), (long)crc(0, out, 16));
    esp_aes_encrypt(&c, in, out); esp_aes_decrypt(&c, out, back);
    say("block: %d, %08lx", memcmp(in, back, 16), (long)crc(0, out, 16));
    say("block of nothing: -%x -%x", -esp_internal_aes_encrypt(NULL, in, out), -esp_internal_aes_decrypt(&c, NULL, out));
    esp_aes_free(NULL);
}

/* Long numbers. */

static uint32_t number(uint32_t c, const mbedtls_mpi *n)
{
    static uint8_t b[1100];
    size_t size = mbedtls_mpi_size(n);
    if (mbedtls_mpi_write_binary(n, b, size)) return 0;
    c = crc(c, &(int){ mbedtls_mpi_cmp_int(n, 0) }, 4);
    return crc(crc(c, &size, 4), b, size);
}
static void random_number(mbedtls_mpi *n, int bits)
{
    mbedtls_mpi_lset(n, 0);
    if (bits) { mbedtls_mpi_fill_random(n, (bits + 7) / 8, noise, NULL); mbedtls_mpi_shift_r(n, (8 - bits % 8) % 8); mbedtls_mpi_set_bit(n, bits - 1, 1); }
    if (roll(4) == 0) mbedtls_mpi_mul_int(n, n, 1), n->private_s = -n->private_s;
    if (mbedtls_mpi_cmp_int(n, 0) == 0) n->private_s = 1;
}
static void products(void)
{
    static const int lengths[] = { 0, 1, 2, 31, 32, 33, 64, 511, 512, 513, 1000, 1024, 1500, 2047, 2048, 2049, 3000, 4095, 4096, 5000, 8200 };
    mbedtls_mpi x, y, z, w, q, r;
    mbedtls_mpi_init(&x); mbedtls_mpi_init(&y); mbedtls_mpi_init(&z); mbedtls_mpi_init(&w); mbedtls_mpi_init(&q); mbedtls_mpi_init(&r);
    const int count = sizeof(lengths) / sizeof(*lengths);
    for (int i = 0; i < count; i++) {
        uint32_t all = 0;
        int wrong = 0;
        for (int j = 0; j < count; j++) {
            if (lengths[i] + lengths[j] > 9000) continue;
            random_number(&x, lengths[i]); random_number(&y, lengths[j]);
            int answer = mbedtls_mpi_mul_mpi(&z, &x, &y);
            all = crc(number(all, &z), &answer, 4);
            if (lengths[j]) { mbedtls_mpi_div_mpi(&q, &r, &z, &y); if (mbedtls_mpi_cmp_mpi(&q, &x) || mbedtls_mpi_cmp_int(&r, 0)) wrong++; }
            answer = mbedtls_mpi_mul_int(&w, &x, dice);
            all = crc(number(all, &w), &answer, 4);
            mbedtls_mpi_copy(&w, &x);
            answer = mbedtls_mpi_mul_mpi(&w, &w, &y); /* in place, either way, and squared */
            all = crc(number(all, &w), &answer, 4);
            mbedtls_mpi_copy(&w, &y);
            answer = mbedtls_mpi_mul_mpi(&w, &x, &w);
            all = crc(number(all, &w), &answer, 4);
            if (lengths[i] <= 4096) { answer = mbedtls_mpi_mul_mpi(&x, &x, &x); all = crc(number(all, &x), &answer, 4); }
        }
        say("products of %d bits: %08lx, %d wrong", lengths[i], (long)all, wrong);
    }
    mbedtls_mpi_free(&x); mbedtls_mpi_free(&y); mbedtls_mpi_free(&z); mbedtls_mpi_free(&w); mbedtls_mpi_free(&q); mbedtls_mpi_free(&r);
}
static void powers(void)
{
    static const int lengths[] = { 2, 17, 32, 33, 160, 512, 513, 1024, 2048, 4096, 4097 };
    mbedtls_mpi x, e, m, z, w, kept;
    mbedtls_mpi_init(&x); mbedtls_mpi_init(&e); mbedtls_mpi_init(&m); mbedtls_mpi_init(&z); mbedtls_mpi_init(&w);
    for (int i = 0; i < sizeof(lengths) / sizeof(*lengths); i++) for (int j = 0; j < 7; j++) {
        static const int powers[] = { 0, 1, 2, 17, 160, 32, 33 };
        mbedtls_mpi_init(&kept);
        random_number(&m, lengths[i]); m.private_s = 1; mbedtls_mpi_set_bit(&m, 0, 1);
        random_number(&x, j == 3 ? lengths[i] + 40 > 4096 ? 4096 : lengths[i] + 40 : 1 + roll(lengths[i])); random_number(&e, powers[j]); if (j != 4 || i) e.private_s = 1;
        int a = mbedtls_mpi_exp_mod(&z, &x, &e, &m, &kept), b = mbedtls_mpi_exp_mod(&w, &x, &e, &m, &kept), c = mbedtls_mpi_exp_mod(&w, &x, &e, &m, NULL);
        say("power %d modulo %d bits: -%x -%x -%x %d %08lx %08lx", powers[j], lengths[i], -a, -b, -c, a ? 0 : mbedtls_mpi_cmp_mpi(&z, &w), (long)(a ? 0 : number(0, &z)), (long)(kept.private_p ? number(0, &kept) : 0));
        if (lengths[i] <= 4096) { a = esp_mpi_mul_mpi_mod(&z, &x, &e, &m); say("  product modulo it: %d %08lx", a, (long)number(0, &z)); }
        mbedtls_mpi_free(&kept);
    }
    random_number(&m, 100); m.private_s = 1; mbedtls_mpi_set_bit(&m, 0, 0); random_number(&e, 20); e.private_s = 1;
    say("even modulus: -%x", -mbedtls_mpi_exp_mod(&z, &x, &e, &m, NULL));
    mbedtls_mpi_set_bit(&m, 0, 1); m.private_s = -1;
    say("negative modulus: -%x", -mbedtls_mpi_exp_mod(&z, &x, &e, &m, NULL));
    m.private_s = 1; e.private_s = -1;
    say("negative power: -%x", -mbedtls_mpi_exp_mod(&z, &x, &e, &m, NULL));
    say("hardware words: %d %d %d %d", (int)esp_mpi_hardware_words(1), (int)esp_mpi_hardware_words(16), (int)esp_mpi_hardware_words(17), (int)esp_mpi_hardware_words(128));

    /* Without memory for one thing after another. */
    e.private_s = 1;
    for (int which = 0; which < 4; which++) for (int at = 1; at < 12; at++) {
        random_number(&x, which == 2 ? 5000 : 900); random_number(&m, 900); m.private_s = 1; mbedtls_mpi_set_bit(&m, 0, 1); random_number(&e, 20); e.private_s = 1;
        mbedtls_mpi_free(&z); mbedtls_mpi_init(&z);
        fails_at = at; allocations = 0; starved = xTaskGetCurrentTaskHandle();
        int answer = which == 0 ? mbedtls_mpi_mul_mpi(&z, &x, &m) : which == 1 ? mbedtls_mpi_exp_mod(&z, &x, &e, &m, NULL) : which == 2 ? mbedtls_mpi_mul_mpi(&z, &x, &x) : mbedtls_mpi_mul_int(&z, &x, 7);
        starved = NULL;
        say("starved %d at %d: -%x", which, at, -answer);
        int after = mbedtls_mpi_mul_mpi(&z, &m, &m); /* the hardware is free again */
        say("  after it: %d %08lx", after, (long)number(0, &z));
    }
    mbedtls_mpi_free(&x); mbedtls_mpi_free(&e); mbedtls_mpi_free(&m); mbedtls_mpi_free(&z); mbedtls_mpi_free(&w);
}

/* All at once, on both cores. */

static SemaphoreHandle_t finished;
static volatile int wrong;
static void busy(void *argument)
{
    int seed = (int)argument;
    uint8_t *mine = malloc(1024), *other = malloc(1024), o[64], p[64], iv[16], key[32];
    for (int i = 0; i < 1024; i++) mine[i] = i * seed;
    memset(key, seed, 32);
    for (int round = 0; round < 60; round++) {
        int kind = (round + seed) % 5;
        union any c;
        begin(kind, &c); update(kind, &c, mine, 1000); finish(kind, &c, o); end(kind, &c);
        begin(kind, &c); for (int i = 0; i < 1000; i += 100) { update(kind, &c, mine + i, 100); if (i == 500) taskYIELD(); } finish(kind, &c, p); end(kind, &c);
        if (memcmp(o, p, sizes[kind])) wrong++;
        esp_aes_context a;
        esp_aes_init(&a); esp_aes_setkey(&a, key, 256);
        memset(iv, 9, 16); esp_aes_crypt_cbc(&a, 1, 1024, iv, mine, other);
        memset(iv, 9, 16); esp_aes_crypt_cbc(&a, 0, 1024, iv, other, other);
        if (memcmp(mine, other, 1024)) wrong++;
        mbedtls_mpi x, y, z;
        mbedtls_mpi_init(&x); mbedtls_mpi_init(&y); mbedtls_mpi_init(&z);
        mbedtls_mpi_read_binary(&x, mine, 128); mbedtls_mpi_read_binary(&y, mine + 200, 128);
        mbedtls_mpi_mul_mpi(&z, &x, &y); mbedtls_mpi_div_mpi(&z, NULL, &z, &y);
        if (mbedtls_mpi_cmp_mpi(&z, &x)) wrong++;
        mbedtls_mpi_free(&x); mbedtls_mpi_free(&y); mbedtls_mpi_free(&z);
    }
    free(mine); free(other);
    xSemaphoreGive(finished);
    vTaskDelete(NULL);
}
static void together(void)
{
    finished = xSemaphoreCreateCounting(6, 0);
    for (int i = 0; i < 6; i++) xTaskCreatePinnedToCore(busy, "busy", 6144, (void *)(i * 2 + 3), 4 + i % 2, NULL, i % portNUM_PROCESSORS);
    for (int i = 0; i < 6; i++) xSemaphoreTake(finished, portMAX_DELAY);
    say("six tasks at once: %d wrong", wrong);
}

int mbedtls_hardware_poll(void *data, unsigned char *out, size_t bytes, size_t *filled);
static void timers(void)
{
    struct mbedtls_timing_hr_time t;
    mbedtls_timing_delay_context d;
    mbedtls_timing_get_timer(&t, 1);
    mbedtls_timing_set_delay(&d, 30, 80);
    int a = mbedtls_timing_get_delay(&d);
    vTaskDelay(pdMS_TO_TICKS(50));
    int b = mbedtls_timing_get_delay(&d);
    vTaskDelay(pdMS_TO_TICKS(50));
    int c = mbedtls_timing_get_delay(&d);
    unsigned long ms = mbedtls_timing_get_timer(&t, 0);
    say("delays: %d %d %d, last %d, %s", a, b, c, (int)mbedtls_timing_get_final_delay(&d), ms >= 90 && ms < 200 ? "about 100 ms" : "another time");
    mbedtls_timing_set_delay(&d, 0, 0);
    say("no delay: %d", mbedtls_timing_get_delay(&d));
    /* The random bytes behind mbedTLS's entropy: all of them, no others, and not twice the same. */
    uint8_t random[2][40];
    size_t filled = 99;
    memset(random, 0, sizeof(random));
    int code = mbedtls_hardware_poll(NULL, random[0], 32, &filled);
    say("random: %d, %d bytes", code, (int)filled);
    mbedtls_hardware_poll(NULL, random[1], 32, &filled);
    int zeros = 0;
    for (int i = 0; i < 32; i++) zeros += !random[0][i];
    say("random: %s, %s, %d after them", zeros < 8 ? "all there" : "missing", memcmp(random[0], random[1], 32) ? "new each time" : "the same again", random[0][32] | random[1][39]);
}

/* GCM: the C's aliases mbedtls_gcm_* are the port's functions. */
static bool refuses_memory;
void *__real_heap_caps_malloc_default(size_t bytes);
void *__wrap_heap_caps_malloc_default(size_t bytes) { return refuses_memory ? NULL : __real_heap_caps_malloc_default(bytes); }
static void sealed(void)
{
    static uint8_t plain[700], sealed[700], back[700], extra[100], nonce[140], tag[20], tag2[20], key[32];
    mbedtls_gcm_context g;
    size_t done = 77;
    /* Test cases 2, 4 and 6 of the paper that defines GCM. */
    static const uint8_t k[16] = { 0xfe, 0xff, 0xe9, 0x92, 0x86, 0x65, 0x73, 0x1c, 0x6d, 0x6a, 0x8f, 0x94, 0x67, 0x30, 0x83, 0x08 };
    static const uint8_t p[60] = { 0xd9, 0x31, 0x32, 0x25, 0xf8, 0x84, 0x06, 0xe5, 0xa5, 0x59, 0x09, 0xc5, 0xaf, 0xf5, 0x26, 0x9a, 0x86, 0xa7, 0xa9, 0x53, 0x15, 0x34, 0xf7, 0xda, 0x2e, 0x4c, 0x30, 0x3d, 0x8a, 0x31,
                                   0x8a, 0x72, 0x1c, 0x3c, 0x0c, 0x95, 0x95, 0x68, 0x09, 0x53, 0x2f, 0xcf, 0x0e, 0x24, 0x49, 0xa6, 0xb5, 0x25, 0xb1, 0x6a, 0xed, 0xf5, 0xaa, 0x0d, 0xe6, 0x57, 0xba, 0x63, 0x7b, 0x39 };
    static const uint8_t a[20] = { 0xfe, 0xed, 0xfa, 0xce, 0xde, 0xad, 0xbe, 0xef, 0xfe, 0xed, 0xfa, 0xce, 0xde, 0xad, 0xbe, 0xef, 0xab, 0xad, 0xda, 0xd2 };
    static const uint8_t n12[12] = { 0xca, 0xfe, 0xba, 0xbe, 0xfa, 0xce, 0xdb, 0xad, 0xde, 0xca, 0xf8, 0x88 };
    static const uint8_t t2[16] = { 0xab, 0x6e, 0x47, 0xd4, 0x2c, 0xec, 0x13, 0xbd, 0xf5, 0x3a, 0x67, 0xb2, 0x12, 0x57, 0xbd, 0xdf };
    static const uint8_t t4[16] = { 0x5b, 0xc9, 0x4f, 0xbc, 0x32, 0x21, 0xa5, 0xdb, 0x94, 0xfa, 0xe9, 0x5a, 0xe7, 0x12, 0x1a, 0x47 };
    static const uint8_t t5[16] = { 0x36, 0x12, 0xd2, 0xe7, 0x9e, 0x3b, 0x07, 0x85, 0x56, 0x1b, 0xe1, 0x4a, 0xac, 0xa2, 0xfc, 0xcb };
    memset(plain, 0, 16);
    mbedtls_gcm_init(&g); mbedtls_gcm_setkey(&g, MBEDTLS_CIPHER_ID_AES, plain, 128);
    int answer = mbedtls_gcm_crypt_and_tag(&g, 1, 16, plain, 12, NULL, 0, plain, sealed, 16, tag);
    say("GCM, case 2: %d, %d", answer, memcmp(tag, t2, 16) == 0);
    mbedtls_gcm_free(&g); mbedtls_gcm_init(&g); mbedtls_gcm_setkey(&g, MBEDTLS_CIPHER_ID_AES, k, 128);
    answer = mbedtls_gcm_crypt_and_tag(&g, 1, 60, n12, 12, a, 20, p, sealed, 16, tag);
    say("GCM, case 4: %d, %d", answer, memcmp(tag, t4, 16) == 0);
    answer = mbedtls_gcm_crypt_and_tag(&g, 1, 60, n12, 8, a, 20, p, sealed, 16, tag);
    say("GCM, case 5: %d, %d", answer, memcmp(tag, t5, 16) == 0);
    mbedtls_gcm_free(&g);
    look_wiped("GCM", &g, sizeof(g));

    /* Lengths, places and keys at random, there and back, whole and in parts. */
    int wrong = 0, let_in = 0, not_cleared = 0;
    uint32_t all = 0;
    for (int run = 0; run < 240; run++) {
        int bits = 128 + 64 * (run % 3), bytes = run < 40 ? run : roll(600), aad = roll(3) ? roll(80) : 0, nonces = run % 4 ? 12 : 1 + roll(120), tags = 4 + roll(13);
        int at = roll(5), to = roll(5), an = roll(4), nn = roll(4);
        noise(NULL, key, 32); noise(NULL, plain, sizeof(plain)); noise(NULL, extra, sizeof(extra)); noise(NULL, nonce, sizeof(nonce));
        memset(sealed, 1, sizeof(sealed)); memset(back, 2, sizeof(back)); memset(tag, 3, 20); memset(tag2, 3, 20);
        mbedtls_gcm_init(&g);
        answer = mbedtls_gcm_setkey(&g, MBEDTLS_CIPHER_ID_AES, key, bits);
        answer |= mbedtls_gcm_crypt_and_tag(&g, 1, bytes, nonce + nn, nonces, extra + an, aad, plain + at, sealed + to, tags, tag);
        all = crc(crc(crc(all, sealed, 700), tag, 20), &answer, 4);
        /* In parts of whole blocks. */
        answer = mbedtls_gcm_starts(&g, 1, nonce + nn, nonces) | mbedtls_gcm_update_ad(&g, extra + an, aad);
        for (int from = 0, part; from < bytes; from += part) {
            part = 16 * (1 + roll(9)); if (part > bytes - from) part = bytes - from;
            answer |= mbedtls_gcm_update(&g, plain + at + from, part, back + from, 0, &done);
            if ((int)done != part) wrong++;
        }
        answer |= mbedtls_gcm_finish(&g, NULL, 0, &done, tag2, tags);
        if (answer || memcmp(tag, tag2, 20) || memcmp(back, sealed + to, bytes)) wrong++;
        if (mbedtls_gcm_auth_decrypt(&g, bytes, nonce + nn, nonces, extra + an, aad, tag, tags, sealed + to, back) || memcmp(back, plain + at, bytes)) wrong++;
        /* In place, and then everything that may not pass. */
        memcpy(back, sealed + to, bytes);
        if (mbedtls_gcm_auth_decrypt(&g, bytes, nonce + nn, nonces, extra + an, aad, tag, tags, back, back) || memcmp(back, plain + at, bytes)) wrong++;
        for (int which = 0; which < 5; which++) {
            uint8_t *place = which == 0 ? tag + roll(tags) : which == 1 ? bytes ? sealed + to + roll(bytes) : NULL : which == 2 ? aad ? extra + an + roll(aad) : NULL : which == 3 ? nonce + nn + roll(nonces) : tag + tags - 1;
            if (!place) continue;
            uint8_t flip = 1 << roll(8);
            *place ^= flip;
            memset(back, 2, sizeof(back));
            answer = mbedtls_gcm_auth_decrypt(&g, bytes, nonce + nn, nonces, extra + an, aad, tag, tags, sealed + to, back);
            if (answer != MBEDTLS_ERR_GCM_AUTH_FAILED) let_in++;
            for (int i = 0; i < bytes; i++) if (back[i]) { not_cleared++; break; }
            if (back[bytes] != 2) not_cleared++;
            *place ^= flip;
        }
        mbedtls_gcm_free(&g);
    }
    say("GCM: %08lx, %d wrong, %d let in, %d not cleared", (long)all, wrong, let_in, not_cleared);

    mbedtls_gcm_init(NULL); mbedtls_gcm_free(NULL); mbedtls_gcm_init(&g);
    for (int bits = 0; bits <= 320; bits += 64) say("GCM key of %d bits: -%x", bits, -mbedtls_gcm_setkey(&g, MBEDTLS_CIPHER_ID_AES, key, bits));
    mbedtls_gcm_setkey(&g, MBEDTLS_CIPHER_ID_AES, key, 128);
    say("GCM out of turn: %d, -%x", mbedtls_gcm_update_ad(&g, extra, 3), -mbedtls_gcm_starts(&g, 1, NULL, 12));
    say("GCM of nothing: -%x -%x -%x -%x", -mbedtls_gcm_starts(NULL, 1, nonce, 12), -mbedtls_gcm_update_ad(NULL, extra, 3), -mbedtls_gcm_update(NULL, plain, 1, back, 1, &done), -mbedtls_gcm_crypt_and_tag(NULL, 1, 1, nonce, 12, extra, 0, plain, back, 16, tag));
    say("GCM nonces: -%x -%x -%x", -mbedtls_gcm_starts(&g, 1, nonce, 0), -mbedtls_gcm_starts(&g, 1, nonce, 1 << 29), -mbedtls_gcm_starts(&g, 1, nonce, 12));
    say("GCM's other data: -%x -%x %d", -mbedtls_gcm_update_ad(&g, NULL, 3), -mbedtls_gcm_update_ad(&g, extra, 1 << 29), mbedtls_gcm_update_ad(&g, NULL, 0));
    done = 77;
    say("GCM's data: -%x", -mbedtls_gcm_update(&g, plain, 16, back, 16, NULL));
    say("GCM's data: -%x %d", -mbedtls_gcm_update(&g, NULL, 0, back, 16, &done), (int)done);
    say("GCM's data: -%x %d", -mbedtls_gcm_update(&g, plain, 16, NULL, 16, &done), (int)done);
    say("GCM over itself: -%x -%x -%x", -mbedtls_gcm_update(&g, plain, 32, plain + 1, 0, &done), -mbedtls_gcm_update(&g, plain, 32, plain + 31, 0, &done), -mbedtls_gcm_update(&g, plain, 32, plain + 32, 0, &done));
    say("GCM's data again: %d, %08lx", mbedtls_gcm_update(&g, plain, 0, back, 0, &done), (long)crc(0, plain, 64));
    for (int n = 0; n < 19; n += n == 4 ? 12 : 1) { memset(tag, 3, 20); int code = mbedtls_gcm_finish(&g, NULL, 0, &done, tag, n); say("GCM tag of %d: -%x %08lx", n, -code, (long)crc(0, tag, 20)); }
    mbedtls_gcm_context unkeyed;
    mbedtls_gcm_init(&unkeyed);
    say("GCM without a key: -%x -%x", -mbedtls_gcm_starts(&unkeyed, 1, nonce, 12), -mbedtls_gcm_crypt_and_tag(&unkeyed, 1, 16, nonce, 12, extra, 0, plain, back, 16, tag));
    /* A second key keeps the first one's hash: C does that too. */
    mbedtls_gcm_setkey(&g, MBEDTLS_CIPHER_ID_AES, key + 9, 128);
    answer = mbedtls_gcm_crypt_and_tag(&g, 1, 32, nonce, 12, extra, 5, plain, back, 16, tag);
    say("GCM, a second key: %d %08lx", answer, (long)crc(crc(0, back, 32), tag, 16));

    /* Another cipher goes to mbedTLS's own. */
    say("GCM with ARIA: -%x", -mbedtls_gcm_setkey(&g, MBEDTLS_CIPHER_ID_ARIA, key, 128));
    answer = mbedtls_gcm_crypt_and_tag(&g, 1, 100, nonce, 12, extra, 13, plain, sealed, 16, tag);
    say("GCM with ARIA: %d %08lx", answer, (long)crc(crc(0, sealed, 100), tag, 16));
    answer = mbedtls_gcm_starts(&g, 1, nonce, 12) | mbedtls_gcm_update_ad(&g, extra, 13) | mbedtls_gcm_update(&g, plain, 100, back, 700, &done) | mbedtls_gcm_finish(&g, back + 600, 100, &done, tag2, 16);
    say("GCM with ARIA: %d, %d the same", answer, !memcmp(tag, tag2, 16) && !memcmp(back, sealed, 100));
    answer = mbedtls_gcm_auth_decrypt(&g, 100, nonce, 12, extra, 13, tag, 16, sealed, back);
    tag[3] ^= 4;
    say("GCM with ARIA: %d, -%x", answer, -mbedtls_gcm_auth_decrypt(&g, 100, nonce, 12, extra, 13, tag, 16, sealed, back));
    refuses_memory = true;
    answer = mbedtls_gcm_setkey(&g, MBEDTLS_CIPHER_ID_ARIA, key, 128);
    refuses_memory = false;
    say("GCM with ARIA and no memory: -%x", -answer);
    answer = mbedtls_gcm_setkey(&g, MBEDTLS_CIPHER_ID_AES, key, 256) | mbedtls_gcm_crypt_and_tag(&g, 1, 32, nonce, 12, extra, 5, plain, back, 16, tag);
    say("GCM with AES again: %d %08lx", answer, (long)crc(crc(0, back, 32), tag, 16));
    mbedtls_gcm_free(&g);
}

/* What they cost: the least of several runs. */

#define CYCLES(name, times, before, ...) do { \
        uint32_t least = ~0u; \
        for (int run = 0; run < (times); run++) { before; uint32_t start = esp_cpu_get_cycle_count(); __VA_ARGS__; uint32_t spent = esp_cpu_get_cycle_count() - start; if (spent < least) least = spent; } \
        NOTE("%-44s %10lu cycles", name, (unsigned long)least); \
    } while (0)

/* How long interrupts are off for: the longest time between two of a timer's, less its period, on the core that does the work. */
static volatile uint32_t last_tick, longest;
static bool IRAM_ATTR on_tick(gptimer_handle_t timer, const gptimer_alarm_event_data_t *event, void *context)
{
    uint32_t now = esp_cpu_get_cycle_count();
    if (now - last_tick > longest) longest = now - last_tick;
    last_tick = now;
    return false;
}
static void lateness(void)
{
    enum { LENGTH = 16384, PERIOD = 20 };
    gptimer_handle_t timer;
    gptimer_config_t config = { .clk_src = GPTIMER_CLK_SRC_DEFAULT, .direction = GPTIMER_COUNT_UP, .resolution_hz = 1000000, .intr_priority = 3 };
    gptimer_alarm_config_t alarm = { .alarm_count = PERIOD, .flags.auto_reload_on_alarm = true };
    gptimer_event_callbacks_t calls = { .on_alarm = on_tick };
    uint8_t *a = malloc(LENGTH), *tag = malloc(16), iv[16];
    memset(a, 7, LENGTH);
    gptimer_new_timer(&config, &timer); gptimer_set_alarm_action(timer, &alarm); gptimer_register_event_callbacks(timer, &calls, NULL); gptimer_enable(timer); gptimer_start(timer);
    esp_aes_context c;
    esp_aes_init(&c); esp_aes_setkey(&c, in, 128);
    mbedtls_gcm_context g;
    mbedtls_gcm_init(&g); mbedtls_gcm_setkey(&g, MBEDTLS_CIPHER_ID_AES, in, 128);
    static const char *names[] = { "nothing", "CTR", "CBC in", "CBC out", "GCM" };
    for (int which = 0; which < 5; which++) {
        for (int ticks = 0; ticks < 2; ticks++) {
            uint32_t least = ~0u, off = 0;
            if (ticks) gptimer_start(timer); else gptimer_stop(timer);
            for (int run = 0; run < 4; run++) {
                size_t offset = 0;
                uint8_t stream[16];
                memcpy(iv, in + 50, 16);
                longest = 0;
                uint32_t start = esp_cpu_get_cycle_count();
                last_tick = start;
                if (which == 0) esp_rom_delay_us(1000);
                else if (which == 1) esp_aes_crypt_ctr(&c, LENGTH, &offset, iv, stream, a, a);
                else if (which < 4) esp_aes_crypt_cbc(&c, which == 2 ? ESP_AES_ENCRYPT : ESP_AES_DECRYPT, LENGTH, iv, a, a);
                else mbedtls_gcm_crypt_and_tag(&g, 1, LENGTH, iv, 12, NULL, 0, a, a, 16, tag);
                uint32_t spent = esp_cpu_get_cycle_count() - start;
                if (spent < least) least = spent;
                if (ticks) esp_rom_delay_us(PERIOD); /* the one that waits still comes */
                if (longest > off) off = longest;
            }
            if (ticks) NOTE("AES-128 %s, 16 KB: %lu cycles between two interrupts %d us apart, %lu with them", names[which], (unsigned long)off, PERIOD, (unsigned long)least);
            else NOTE("AES-128 %s, 16 KB: %lu cycles without interrupts", names[which], (unsigned long)least);
        }
    }
    gptimer_stop(timer); gptimer_disable(timer); gptimer_del_timer(timer);
    say("16 KB: %08lx %08lx", (long)crc(0, a, LENGTH), (long)crc(0, tag, 16));
    mbedtls_gcm_free(&g); free(a); free(tag);
}
#if CONFIG_BLOOD_AES_MOST_BLOCKS
const uint32_t blood_aes_most_blocks = CONFIG_BLOOD_AES_MOST_BLOCKS;
#endif

static void costs(void)
{
    uint8_t o[80], iv[16] = { 0 }, stream[16], tag[16];
    for (int software = 0; software < 2; software++) for (int kind = 0; kind < 5; kind++) {
        if (software == 0 && kind == 1) continue;
        if (software) esp_sha_lock_engine(engines[kind]);
        char name[60];
        for (int n = 64; n <= 4096; n *= 8) {
            union any c;
            snprintf(name, sizeof(name), "%s, %s, %d bytes", names[kind], software ? "software" : "hardware", n);
            CYCLES(name, 10, , begin(kind, &c); update(kind, &c, in, n); finish(kind, &c, o); end(kind, &c));
        }
        if (software) esp_sha_unlock_engine(engines[kind]);
    }
    esp_aes_context a;
    esp_aes_init(&a); esp_aes_setkey(&a, in, 128);
    CYCLES("AES-128, a block", 20, , esp_aes_crypt_ecb(&a, 1, in, out));
    CYCLES("AES-128 CBC, 1024 bytes in", 10, , esp_aes_crypt_cbc(&a, 1, 1024, iv, in, out));
    CYCLES("AES-128 CBC, 1024 bytes out", 10, , esp_aes_crypt_cbc(&a, 0, 1024, iv, in, out));
    size_t offset = 0;
    CYCLES("AES-128 CTR, 16 bytes", 10, , esp_aes_crypt_ctr(&a, 16, &offset, iv, stream, in, out));
    CYCLES("AES-128 CTR, 1024 bytes", 10, , esp_aes_crypt_ctr(&a, 1024, &offset, iv, stream, in, out));
    CYCLES("AES-128 CTR, 1024 bytes, off by one", 10, , esp_aes_crypt_ctr(&a, 1024, &offset, iv, stream, in + 1, out));
    mbedtls_gcm_context g;
    mbedtls_gcm_init(&g); mbedtls_gcm_setkey(&g, MBEDTLS_CIPHER_ID_AES, in, 128);
    CYCLES("AES-128 GCM, 1024 bytes", 10, , mbedtls_gcm_crypt_and_tag(&g, 1, 1024, in, 12, in, 13, in, out, 16, tag));
    say("GCM: %08lx", (long)crc(crc(0, out, 1024), tag, 16));
    CYCLES("AES-128 GCM, 1024 bytes, off by one", 10, , mbedtls_gcm_crypt_and_tag(&g, 1, 1024, in, 12, in, 13, in + 1, out + 1, 16, tag));

    mbedtls_mpi x, y, z;
    mbedtls_mpi_init(&x); mbedtls_mpi_init(&y); mbedtls_mpi_init(&z);
    for (int bits = 256; bits <= 2048; bits *= 2) {
        char name[60];
        mbedtls_mpi_read_binary(&x, in, bits / 8); mbedtls_mpi_read_binary(&y, in + 300, bits / 8);
        snprintf(name, sizeof(name), "a product of two %d-bit numbers", bits);
        CYCLES(name, 10, , mbedtls_mpi_mul_mpi(&z, &x, &y));
    }
    /* A key made for this test: finding one takes minutes in QEMU. */
    extern const uint8_t pem[] asm("_binary_rsa_key_pem_start"), pem_end[] asm("_binary_rsa_key_pem_end");
    dice = 77;
    mbedtls_pk_context pk;
    mbedtls_pk_init(&pk);
    say("key: %d", mbedtls_pk_parse_key(&pk, pem, pem_end - pem, NULL, 0, noise, NULL));
    mbedtls_rsa_context *rsa = mbedtls_pk_rsa(pk);
    static uint8_t signature[256];
    CYCLES("RSA-2048, a signature", 3, , mbedtls_rsa_pkcs1_sign(rsa, noise, NULL, MBEDTLS_MD_SHA256, 32, in, signature));
    say("signature: %08lx, checked: %d", (long)crc(0, signature, 256), mbedtls_rsa_pkcs1_verify(rsa, MBEDTLS_MD_SHA256, 32, in, signature));
    CYCLES("RSA-2048, a check", 3, , mbedtls_rsa_pkcs1_verify(rsa, MBEDTLS_MD_SHA256, 32, in, signature));
    signature[9] ^= 1;
    say("changed: -%x", -mbedtls_rsa_pkcs1_verify(rsa, MBEDTLS_MD_SHA256, 32, in, signature));
    mbedtls_ecdsa_context ec;
    mbedtls_ecdsa_init(&ec);
    size_t bytes = 0;
    say("EC key: %d", mbedtls_ecdsa_genkey(&ec, MBEDTLS_ECP_DP_SECP256R1, noise, NULL));
    CYCLES("ECDSA P-256, a signature", 3, , mbedtls_ecdsa_write_signature(&ec, MBEDTLS_MD_SHA256, in, 32, o, sizeof(o), &bytes, noise, NULL));
    say("signature: %08lx, checked: %d", (long)crc(0, o, bytes), mbedtls_ecdsa_read_signature(&ec, in, 32, o, bytes));
    CYCLES("ECDSA P-256, a check", 3, , mbedtls_ecdsa_read_signature(&ec, in, 32, o, bytes));
    o[bytes - 1] ^= 1;
    say("changed: -%x", -mbedtls_ecdsa_read_signature(&ec, in, 32, o, bytes));
    mbedtls_mpi_free(&x); mbedtls_mpi_free(&y); mbedtls_mpi_free(&z); mbedtls_pk_free(&pk); mbedtls_ecdsa_free(&ec); mbedtls_gcm_free(&g);
}

void app_main(void)
{
    noise(NULL, in, sizeof(in));
    hashes();
    ciphers();
    products();
    powers();
    together();
    timers();
    sealed();
    costs();
    lateness();
    NOTE("%u bytes of main's stack never used", (unsigned)uxTaskGetStackHighWaterMark(NULL));
    printf("all cases done\n");
}
