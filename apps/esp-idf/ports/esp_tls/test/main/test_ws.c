/* The WebSocket transport over a parent that plays from a script, so that every byte and every error is the same in each run. */
#include <errno.h>
#include <stdlib.h>
#include "support.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_tls_crypto.h"
#include "esp_transport.h"
#include "esp_transport_internal.h"
#include "esp_transport_tcp.h"
#include "esp_transport_ws.h"

static struct {
    uint8_t in[8500];
    int in_bytes, in_at;
    int fill_at, fill, filled; /* a payload too long to keep: this many bytes, made up at this place */
    uint32_t fill_mask;
    int piece;              /* the most one read gives */
    int read_fails_at, read_answer;   /* the read that answers something else */
    int reads, writes, write_fails_at, write_answer;
    int poll_read, poll_write;
    int connect;
    bool answers;           /* a handshake, from the request's own key */
    const char *format;     /* of the answer, with a %s for the key */
    const uint8_t *more; int more_bytes;
    uint8_t out[3000];
    int out_bytes;
    uint32_t out_mask; /* of a payload too long to keep */
    bool has_mask;
} wire;

static int wire_connect(esp_transport_handle_t t, const char *host, int port, int ms) { say("  parent connects to %s:%d in %d", host, port, ms); return wire.connect; }
static int wire_close(esp_transport_handle_t t) { say("  parent closes"); return 7; }
static int wire_poll_read(esp_transport_handle_t t, int ms) { return wire.poll_read; }
static int wire_poll_write(esp_transport_handle_t t, int ms) { return wire.poll_write; }
static int wire_socket(esp_transport_handle_t t) { return 55; }

static void answer(void)
{
    char key[80] = "", accept[40] = "";
    char *at = strstr((char *)wire.out, "Sec-WebSocket-Key: ");
    if (at) sscanf(at + 19, "%30s", key);
    strcat(key, "258EAFA5-E914-47DA-95CA-C5AB0DC85B11");
    uint8_t hash[20];
    size_t n = 0;
    esp_crypto_sha1((uint8_t *)key, strlen(key), hash);
    esp_crypto_base64_encode((uint8_t *)accept, sizeof(accept), &n, hash, 20);
    wire.in_at = 0;
    wire.in_bytes = snprintf((char *)wire.in, 4000, wire.format, accept);
    memcpy(wire.in + wire.in_bytes, wire.more, wire.more_bytes);
    wire.in_bytes += wire.more_bytes;
}
static int wire_write(esp_transport_handle_t t, const char *data, int bytes, int ms)
{
    if (++wire.writes == wire.write_fails_at) return wire.write_answer;
    if (bytes < 0) { say("  parent can't write %d", bytes); return -1; }
    if (bytes > 1500) { /* its header came just before */
        memcpy(&wire.out_mask, wire.out + wire.out_bytes - 4, 4);
        uint32_t sum = 0;
        for (int i = 0; i < bytes; i++) sum = sum * 31 + (uint8_t)(data[i] ^ wire.out_mask >> i % 4 * 8);
        say("  > a payload of %d, %08lx", bytes, (unsigned long)sum);
        wire.has_mask = true;
        return bytes;
    }
    memcpy(wire.out + wire.out_bytes, data, bytes);
    wire.out_bytes += bytes;
    if (wire.answers) answer();
    return bytes;
}
static int wire_read(esp_transport_handle_t t, char *out, int bytes, int ms)
{
    if (++wire.reads == wire.read_fails_at) return wire.read_answer;
    bool fills = wire.filled < wire.fill && wire.in_at == wire.fill_at;
    int n = fills ? wire.fill - wire.filled : wire.filled < wire.fill ? wire.fill_at - wire.in_at : wire.in_bytes - wire.in_at;
    if (n > bytes) n = bytes;
    if (wire.piece && n > wire.piece) n = wire.piece;
    if (fills) { for (int i = 0; i < n; i++, wire.filled++) out[i] = (wire.filled * 5 + 1) ^ (wire.fill_mask >> wire.filled % 4 * 8); return n; }
    memcpy(out, wire.in + wire.in_at, n);
    wire.in_at += n;
    return n;
}

static esp_transport_handle_t parent(void)
{
    esp_transport_handle_t t = esp_transport_init();
    esp_transport_set_func(t, wire_connect, wire_read, wire_write, wire_close, wire_poll_read, wire_poll_write, NULL);
    t->_get_socket = wire_socket;
    return t;
}
static void reset(void)
{
    memset(&wire, 0, offsetof(typeof(wire), out)); wire.out_bytes = 0;
    wire.poll_read = wire.poll_write = 1;
}

#define OK_HEAD "HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\n"
#define OK OK_HEAD "Connection: Upgrade\r\nSec-WebSocket-Accept: %s\r\n\r\n"

static void show_request(void)
{
    wire.out[wire.out_bytes] = 0;
    char *line = (char *)wire.out, *end;
    while ((end = strstr(line, "\r\n"))) { *end = 0; say("  > %s", line); line = end + 2; }
    if (*line) say("  > %s", line);
}

static void shake(const char *name, const char *format, int piece, int read_fails_at, int read_answer, struct fault fault)
{
    esp_transport_handle_t p = parent(), t = esp_transport_ws_init(p);
    reset();
    wire.answers = true; wire.format = format; wire.piece = piece; wire.read_fails_at = read_fails_at; wire.read_answer = read_answer;
    watch(fault, false);
    int answer = esp_transport_connect(t, "host", 81, 1234);
    unwatch();
    say("%s: %d, status %d, %d reads", name, answer, esp_transport_ws_get_upgrade_request_status(t), wire.reads);
    esp_transport_destroy(t); esp_transport_destroy(p);
}

static void handshakes(void)
{
    static const uint8_t first[] = { 0x81, 5, 'h', 'e', 'l', 'l', 'o', 0x82, 3, 1, 2, 3 };
    esp_transport_handle_t p = parent(), t = esp_transport_ws_init(p);
    say("made: port %d, socket %d", esp_transport_get_default_port(t), esp_transport_get_socket(t));
    for (int more = 0; more <= sizeof(first); more += 3) {
        reset();
        wire.answers = true; wire.format = OK; wire.more = first; wire.more_bytes = more;
        say("frames in the answer: %d", more);
        say("connected: %d", esp_transport_connect(t, "host.test", 80, 99));
        say("status: %d", esp_transport_ws_get_upgrade_request_status(t));
        if (more == 0) show_request();
        wire.answers = false;
        /* What is missing comes later. */
        memcpy(wire.in, first + more, sizeof(first) - more); wire.in_at = 0; wire.in_bytes = sizeof(first) - more;
        char b[8] = "";
        for (int i = 0; i < 4; i++) { int n = esp_transport_read(t, b, 4, 9); say("  read %d %.*s opcode %x fin %d length %d", n, n > 0 && b[0] >= ' ' ? n : 0, b, esp_transport_ws_get_read_opcode(t), esp_transport_ws_get_fin_flag(t), esp_transport_ws_get_read_payload_len(t)); }
    }
    esp_transport_ws_config_t config = { .ws_path = "/a/path?x=1", .sub_protocol = "chat", .user_agent = "me", .headers = "X-One: 1\r\nX-Two: 2\r\n", .auth = "Basic abc", .propagate_control_frames = false };
    say("configured: %x", esp_transport_ws_set_config(t, &config));
    reset(); wire.answers = true; wire.format = OK;
    say("connected: %d", esp_transport_connect(t, "host.test", 80, 99));
    show_request();
    say("unset: %x %x %x %x", esp_transport_ws_set_subprotocol(t, NULL), esp_transport_ws_set_user_agent(t, NULL), esp_transport_ws_set_headers(t, NULL), esp_transport_ws_set_auth(t, NULL));
    esp_transport_ws_set_path(t, "/");
    reset(); wire.answers = true; wire.format = OK;
    say("connected: %d", esp_transport_connect(t, "host.test", 80, 99));
    show_request();
    say("nothing: %x %x %x %x %x", esp_transport_ws_set_subprotocol(NULL, ""), esp_transport_ws_set_user_agent(NULL, ""), esp_transport_ws_set_headers(NULL, ""), esp_transport_ws_set_auth(NULL, ""), esp_transport_ws_set_config(NULL, &config));
    esp_transport_ws_set_path(NULL, "/");
    say("nothing: %p %x", esp_transport_ws_init(NULL), esp_transport_ws_send_raw(NULL, 1, "", 0, 0));
    say("payload's transport: %d", esp_transport_get_payload_transport_handle(t) == p);

    /* Requests around the buffer's size. */
    char *text = malloc(600);
    for (int which = 0; which < 5; which++) for (int n = 0; n < 600; n = n < 200 ? n + 200 : n + 1) {
        memset(text, 'a', n); text[n] = 0;
        esp_transport_ws_set_path(t, "/"); esp_transport_ws_set_subprotocol(t, NULL); esp_transport_ws_set_headers(t, NULL); esp_transport_ws_set_auth(t, NULL); esp_transport_ws_set_user_agent(t, NULL);
        if (which == 0) esp_transport_ws_set_path(t, text); else if (which == 1) esp_transport_ws_set_subprotocol(t, text);
        else if (which == 2) esp_transport_ws_set_auth(t, text); else if (which == 3) esp_transport_ws_set_headers(t, text); else esp_transport_ws_set_user_agent(t, text);
        reset(); wire.answers = true; wire.format = OK;
        static int last, last_n;
        esp_log_level_set("transport_ws", n > 250 && last ? ESP_LOG_NONE : ESP_LOG_WARN);
        int answer = esp_transport_connect(t, "h", 1, 1);
        esp_log_level_set("transport_ws", CONFIG_LOG_DEFAULT_LEVEL);
        if (n == 0 || answer != last) { say("request %d of %d: %d, %d bytes; before it %d", which, n, answer, wire.out_bytes, last_n); }
        last = answer; last_n = n;
    }
    free(text);
    say("closed %d", esp_transport_close(t));
    say("destroyed %x", esp_transport_destroy(t));
    esp_transport_destroy(p);

    struct fault none = { NONE };
    for (int piece = 1; piece < 70; piece += 17) shake("in pieces", OK, piece, 0, 0, none);
    shake("status 200", "HTTP/1.1 200 OK\r\nSec-WebSocket-Accept: %s\r\n\r\n", 0, 0, 0, none);
    shake("status 401", "HTTP/1.1 401 No\r\n\r\n", 0, 0, 0, none);
    shake("status 0", "HTTP/1.1 000 No\r\nSec-WebSocket-Accept: %s\r\n\r\n", 0, 0, 0, none);
    shake("status text", "HTTP/1.1 abc\r\nSec-WebSocket-Accept: %s\r\n\r\n", 0, 0, 0, none);
    shake("status short", "HTTP/1.1 5\r\nSec-WebSocket-Accept: %s\r\n\r\n", 0, 0, 0, none);
    shake("status after spaces", "HTTP/1.1   101\r\nSec-WebSocket-Accept: %s\r\n\r\n", 0, 0, 0, none);
    shake("status negative", "HTTP/1.1 -12\r\nSec-WebSocket-Accept: %s\r\n\r\n", 0, 0, 0, none);
    shake("no version", "101 Switching\r\nSec-WebSocket-Accept: %s\r\n\r\n", 0, 0, 0, none);
    shake("no space", "HTTP/1.1\r\nSec-WebSocket-Accept:%s\r\n\r\n", 0, 0, 0, none);
    shake("version later", "x\r\nhttp/1.1 102 x\r\nsec-websocket-ACCEPT:   \t%s \t \r\n\r\n", 0, 0, 0, none);
    shake("another key", OK_HEAD "Sec-WebSocket-Accept: AAAAAAAAAAAAAAAAAAAAAAAAAAA=\r\n\r\n", 0, 0, 0, none);
    shake("key cut", OK_HEAD "Sec-WebSocket-Accept: %.27s\r\n\r\n", 0, 0, 0, none);
    shake("key and more", OK_HEAD "Sec-WebSocket-Accept: %sx\r\n\r\n", 0, 0, 0, none);
    shake("empty key", OK_HEAD "Sec-WebSocket-Accept:\r\n\r\n", 0, 0, 0, none);
    shake("blank key", OK_HEAD "Sec-WebSocket-Accept:   \r\n\r\n", 0, 0, 0, none);
    shake("no key", OK_HEAD "\r\n", 0, 0, 0, none);
    shake("no end", OK_HEAD "Sec-WebSocket-Accept: %s\r\n", 0, 0, 0, none);
    shake("nothing", "", 0, 0, 0, none);
    shake("first read fails", OK, 0, 1, -1, none);
    shake("second read fails", OK, 50, 2, -2, none);
    shake("second read times out", OK, 50, 2, 0, none);
    shake("no random numbers", OK, 0, 0, 0, (struct fault){ RANDOM, 1 });
    static char big[900];
    for (int n = 340; n < 450; n++) { /* answers around the buffer's size */
        snprintf(big, sizeof(big), "HTTP/1.1 101 a\r\nX: %0*d\r\nSec-WebSocket-Accept: %%s\r\n\r\n", n, 0);
        esp_transport_handle_t p = parent(), t = esp_transport_ws_init(p);
        reset(); wire.answers = true; wire.format = big;
        esp_log_level_set("transport_ws", ESP_LOG_NONE);
        int answer = esp_transport_connect(t, "h", 1, 1);
        esp_log_level_set("transport_ws", CONFIG_LOG_DEFAULT_LEVEL);
        static int last = 1;
        if (answer != last) say("answer of %d bytes: %d", wire.in_bytes, answer);
        last = answer;
        esp_transport_destroy(t); esp_transport_destroy(p);
    }
    for (int which = 0; which < 3; which++) {
        esp_transport_handle_t p = parent(), t = esp_transport_ws_init(p);
        reset(); wire.answers = true; wire.format = OK;
        if (which == 0) wire.connect = -1; else { wire.write_fails_at = 1; wire.write_answer = which - 2; }
        say("parent refuses %d: %d", which, esp_transport_connect(t, "h", 1, 1));
        esp_transport_destroy(t); esp_transport_destroy(p);
    }
}

/* What was written, with its mask taken off. */
static void show_frames(void)
{
    for (int at = 0; at < wire.out_bytes; ) {
        const uint8_t *f = wire.out + at;
        unsigned bytes = f[1] & 127, head = 2;
        if (bytes == 126) { bytes = f[2] << 8 | f[3]; head = 4; } else if (bytes == 127) { bytes = f[6] << 24 | f[7] << 16 | f[8] << 8 | f[9]; head = 10; }
        uint32_t mask;
        memcpy(&mask, f + head, 4);
        if (wire.has_mask) { say("  > %02x masked %d, length %u in %u, mask %s", f[0], f[1] >> 7, bytes, head, mask ? "set" : "0"); return; }
        uint8_t *data = wire.out + at + head + 4;
        for (unsigned i = 0; i < bytes && at + head + 4 + i < wire.out_bytes; i++) data[i] ^= mask >> i % 4 * 8;
        say("  > %02x masked %d, length %u in %u, mask %s, %08lx", f[0], f[1] >> 7, bytes, head, mask ? "set" : "0", (unsigned long)crc(data, bytes));
        at += head + 4 + bytes;
    }
}

static esp_transport_handle_t ready(esp_transport_handle_t p, bool propagates)
{
    esp_transport_handle_t t = esp_transport_ws_init(p);
    esp_transport_ws_config_t config = { .propagate_control_frames = propagates };
    esp_transport_ws_set_config(t, &config);
    reset(); wire.answers = true; wire.format = OK;
    esp_transport_connect(t, "h", 1, 1);
    reset();
    return t;
}

static void writing(void)
{
    const int size = 66000 + 4;
    char *data = malloc(size);
#define FILL() for (int i = 0; i < size; i++) data[i] = i * 7
#define IS_KEPT() ({ bool kept = true; for (int i = 0; i < size; i++) kept &= data[i] == (char)(i * 7); kept ? "kept" : "changed"; })
    FILL();
    esp_transport_handle_t p = parent(), t = ready(p, false);
    static const int lengths[] = { 1, 2, 3, 4, 5, 124, 125, 126, 127, 128, 1000, 65535, 65536, 66000 };
    for (int shift = 0; shift < 4; shift++) for (int i = 0; i < sizeof(lengths) / sizeof(*lengths); i++) {
        reset();
        watch((struct fault){ NONE }, false);
        int n = esp_transport_write(t, data + shift, lengths[i], 5);
        unwatch();
        say("write %d at %d: %d, buffer %s", lengths[i], shift, n, IS_KEPT());
        show_frames();
    }
    reset();
    watch((struct fault){ NONE }, false);
    say("ping: %d", esp_transport_write(t, NULL, 0, 5));
    static const int kinds[] = { 0, 1, 2, 0x81, 0x89, 0x8A, 0x88, 0x101, -1 };
    for (int i = 0; i < sizeof(kinds) / sizeof(*kinds); i++) say("raw %x: %d %d", kinds[i], esp_transport_ws_send_raw(t, kinds[i], data, 7, 5), esp_transport_ws_send_raw(t, kinds[i], NULL, 0, 5));
    show_frames();
    for (int ready = -1; ready < 1; ready++) { wire.poll_write = ready; say("parent not ready %d: %d", ready, esp_transport_write(t, data, 9, 5)); }
    wire.poll_write = 1;
    for (int at = 1; at < 3; at++) for (int answer = -1; answer < 6; answer += 3) {
        reset(); wire.write_fails_at = at; wire.write_answer = answer;
        int n = esp_transport_write(t, data, 9, 5);
        say("parent's write %d answers %d: %d, buffer %s", at, answer, n, IS_KEPT());
        FILL();
    }
    unwatch();
    watch((struct fault){ RANDOM, 1 }, false);
    reset();
    int n = esp_transport_write(t, data, 9, 5);
    unwatch();
    say("no random numbers: %d, %d bytes out", n, wire.out_bytes);
    free(data);
    esp_transport_destroy(t); esp_transport_destroy(p);
}

static int put_frame(int at, int first, int form, unsigned bytes, uint32_t mask, unsigned real)
{
    uint8_t *f = wire.in + at;
    int n = 0;
    f[n++] = first;
    int top = mask ? 0x80 : 0;
    if (form == 1) f[n++] = top | bytes;
    else if (form == 2) { f[n++] = top | 126; f[n++] = bytes >> 8; f[n++] = bytes; }
    else { f[n++] = top | 127; for (int i = 0; i < 4; i++) f[n++] = form == 9 && i == 1; for (int i = 24; i >= 0; i -= 8) f[n++] = bytes >> i; }
    if (mask) { memcpy(f + n, &mask, 4); n += 4; }
    if (real > 1500) { wire.fill_at = at + n; wire.fill = real; wire.fill_mask = mask; return at + n; }
    for (unsigned i = 0; i < real; i++) f[n++] = (i * 5 + 1) ^ (mask >> i % 4 * 8);
    return at + n;
}

static void read_all(const char *name, esp_transport_handle_t t, char *out, int room, int most)
{
    uint32_t all = 0;
    int n = 1, zeros = 0, got = 0, reads = 0;
    while (reads++ < most && zeros < 3) {
        n = esp_transport_read(t, out, room, 5);
        if (n <= 0) zeros++;
        if (n > 0) { all = all * 31 + crc(out, n); got += n; }
        if (reads < 9 || n < 0) say("  %s: %d, opcode %x, fin %d, length %d", name, n, esp_transport_ws_get_read_opcode(t), esp_transport_ws_get_fin_flag(t), esp_transport_ws_get_read_payload_len(t));
    }
    say("  %s: %d bytes in all, %08lx", name, got, (unsigned long)all);
}

static void reading(void)
{
    static char out[6500];
    esp_transport_handle_t p = parent(), t = ready(p, false);
    static const struct { int first, form; unsigned bytes; uint32_t mask; unsigned real; const char *name; } frames[] = {
        { 0x82, 1, 0, 0, 0, "empty" }, { 0x82, 1, 1, 0, 1, "one byte" }, { 0x01, 1, 125, 0, 125, "text, not the last" }, { 0x82, 2, 126, 0, 126, "in two" },
        { 0x82, 2, 5, 0, 5, "short in two" }, { 0x82, 2, 65535, 0, 65535, "the most in two" }, { 0x82, 8, 65536, 0, 65536, "in eight" }, { 0x82, 8, 7, 0, 7, "short in eight" },
        { 0x82, 9, 7, 0, 7, "more than 32 bits" }, { 0x82, 8, 0x80000000, 0, 7, "bit 31" }, { 0x82, 8, 0x7FFFFFFF, 0, 7, "never ends" }, { 0x82, 1, 9, 0x44332211, 9, "masked" },
        { 0x82, 2, 300, 0x0000FF00, 300, "masked in two" }, { 0x82, 1, 0, 0x44332211, 0, "masked, empty" }, { 0x82, 1, 20, 0, 9, "cut" }, { 0xF3, 1, 4, 0, 4, "odd kind" },
        { 0x89, 1, 0, 0, 0, "ping" }, { 0x89, 1, 5, 0, 5, "ping with data" }, { 0x89, 1, 125, 0, 125, "the most ping" }, { 0x89, 2, 126, 0, 126, "too much ping" },
        { 0x89, 1, 5, 0x55443322, 5, "masked ping" }, { 0x89, 1, 5, 0, 2, "ping cut" }, { 0x8A, 1, 0, 0, 0, "pong" }, { 0x8A, 1, 3, 0, 3, "pong with data" }, { 0x8B, 1, 3, 0, 3, "odd control" },
    };
    for (int room = 4; room <= 6500; room = room * 40 + 1) for (int piece = 0; piece < 2000; piece = piece * 100 + 3) for (int i = 0; i < sizeof(frames) / sizeof(*frames); i++) {
        if (piece && room < 100 && frames[i].bytes > 1000) continue;
        esp_transport_destroy(t);
        t = ready(p, false);
        wire.piece = piece;
        int at = put_frame(0, frames[i].first, frames[i].form, frames[i].bytes, frames[i].mask, frames[i].real);
        wire.in_bytes = put_frame(at, 0x81, 1, 3, 0, 3);
        say("%s, room for %d, pieces of %d", frames[i].name, room, piece);
        watch((struct fault){ NONE }, false);
        read_all("read", t, out, room, frames[i].bytes > 100000 ? 6 : 70000);
        unwatch();
        show_frames();
    }
    /* The app takes the control frames, or reads the payload from the parent. */
    esp_transport_destroy(t);
    t = ready(p, true);
    wire.in_bytes = put_frame(put_frame(put_frame(put_frame(0, 0x89, 1, 5, 0, 5), 0x88, 1, 2, 0, 2), 0x8A, 1, 0, 0, 0), 0x82, 1, 9, 0, 9);
    for (int i = 0, n; i < 5; i++) n = esp_transport_read(t, out, 100, 5), say("control frame for the app: %d, opcode %x, length %d", n, esp_transport_ws_get_read_opcode(t), esp_transport_ws_get_read_payload_len(t));
    reset();
    wire.in_bytes = put_frame(put_frame(0, 0x82, 1, 9, 0, 9), 0x82, 1, 3, 0, 3);
    say("half a frame: %d", esp_transport_read(t, out, 4, 5));
    say("its parent: %d", esp_transport_read(esp_transport_get_payload_transport_handle(t), out, 5, 5));
    say("the next: %d", esp_transport_read(t, out, 100, 5));
    say("the next: %d", esp_transport_ws_get_read_payload_len(t));
    say("nothing asked: %d %d %d", esp_transport_poll_read(t, 5), esp_transport_poll_write(t, 5), esp_transport_get_socket(t));
    esp_transport_destroy(t);

    /* Every read of a frame's parts that fails, and every write of an answer. */
    for (int which = 0; which < 3; which++) for (int fails = 1; fails < 6; fails++) for (int answer = -3; answer <= 0; answer++) {
        t = ready(p, false);
        wire.read_fails_at = fails; wire.read_answer = answer;
        wire.in_bytes = put_frame(put_frame(0, which == 2 ? 0x89 : 0x82, which == 1 ? 2 : 1, 9, 0x01020304, 9), 0x81, 1, 2, 0, 2);
        say("frame %d, parent's read %d answers %d", which, fails, answer);
        read_all("read", t, out, 100, 4);
        esp_transport_destroy(t);
    }
    for (int fails = 1; fails < 3; fails++) for (int answer = -1; answer < 2; answer++) {
        t = ready(p, false);
        wire.write_fails_at = fails; wire.write_answer = answer;
        wire.in_bytes = put_frame(0, 0x89, 1, 9, 0, 9);
        say("ping, parent's write %d answers %d: %d", fails, answer, esp_transport_read(t, out, 100, 5));
        esp_transport_destroy(t);
    }
    t = ready(p, false);
    for (int ready = -1; ready < 1; ready++) { wire.poll_read = ready; int n = esp_transport_read(t, out, 100, 5); say("parent not ready %d: %d %x", ready, n, esp_transport_ws_get_read_opcode(t)); }
    wire.poll_read = 1;
    wire.in_bytes = put_frame(0, 0x89, 1, 9, 0, 9);
    watch((struct fault){ ALLOCATION, 1 }, false);
    int n = esp_transport_read(t, out, 100, 5);
    unwatch();
    say("ping without memory: %d", n);
    esp_transport_destroy(t); esp_transport_destroy(p);
}

/* Bytes at random, in pieces at random: the same ones in every build. */
static uint32_t dice;
static uint32_t roll(uint32_t most) { dice = dice * 1664525 + 1013904223; return (dice >> 8) % most; }
static void noise(void)
{
    static char out[2048];
    esp_transport_handle_t p = parent();
    esp_log_level_set("transport_ws", ESP_LOG_NONE);
    uint32_t all = 0;
    int got = 0, failed = 0, reads = 0;
    for (int run = 0; run < 1500; run++) {
        dice = run * 7919 + 1;
        esp_transport_handle_t t = ready(p, roll(3) == 0);
        int at = 0;
        while (at < 6000) {
            static const uint8_t kinds[] = { 0x82, 0x81, 0x01, 0x80, 0x89, 0x8A, 0x02 };
            if (roll(12) == 0) { for (int i = 0; i < 20; i++) wire.in[at++] = roll(256); continue; }
            unsigned bytes = roll(3) ? roll(130) : roll(1500);
            at = put_frame(at, kinds[roll(7)], bytes > 125 ? roll(4) ? 2 : 8 : roll(5) ? 1 : 2, bytes, roll(6) ? 0 : dice, roll(30) ? bytes : roll(bytes + 1));
        }
        wire.in_bytes = at;
        wire.piece = roll(4) ? roll(400) + 1 : 0;
        if (roll(3) == 0) { wire.read_fails_at = roll(30) + 1; wire.read_answer = (int)roll(4) - 3; }
        for (int i = 0; i < 60; i++) {
            wire.poll_read = wire.in_at < wire.in_bytes; wire.out_bytes = 0; reads++;
            int room = roll(3) ? roll(2000) + 4 : roll(20) + 4;
            watch((struct fault){ NONE }, false);
            int n = esp_transport_read(t, out, room, 1);
            unwatch();
            if (n > 0) got += n; else if (n < 0) failed++;
            all = all * 31 + n; all = all * 31 + crc(out, n > 0 ? n : 0); all = all * 31 + esp_transport_ws_get_read_opcode(t) + (esp_transport_ws_get_fin_flag(t) << 16);
            all = all * 31 + crc(wire.out, wire.out_bytes);
        }
        esp_transport_destroy(t);
        if (run % 100 == 99) say("noise %d: %d reads, %d bytes, %d failed, %08lx", run, reads, got, failed, (unsigned long)all);
    }
    esp_log_level_set("transport_ws", CONFIG_LOG_DEFAULT_LEVEL);
    esp_transport_destroy(p);
}

static void starve(void)
{
    esp_transport_handle_t p = parent();
    for (int at = 1; at < 5; at++) {
        size_t before = heap_now();
        watch((struct fault){ ALLOCATION, at }, false);
        esp_transport_handle_t t = esp_transport_ws_init(p);
        unwatch();
        say("without its allocation %d: %s", at, t ? "made" : "none");
        esp_transport_destroy(t);
        say("  lost %d", (int)(before - heap_now()));
    }
    esp_transport_ws_config_t config = { "/x", "sub", "agent", "a: b\r\n", "auth", true };
    for (int at = 1; at < 7; at++) {
        esp_transport_handle_t t = esp_transport_ws_init(p);
        watch((struct fault){ ALLOCATION, at }, false);
        esp_err_t answer = esp_transport_ws_set_config(t, &config);
        unwatch();
        say("settings without allocation %d: %x", at, answer);
        watch((struct fault){ ALLOCATION, 1 }, false);
        esp_transport_ws_set_path(t, "/y");
        unwatch();
        esp_transport_destroy(t);
    }
    esp_transport_destroy(p);
}

/* The end of a connection takes a real socket. */
static void ends(void *argument)
{
    static const char *names[] = { "server closes", "server talks on", "server stays", "select fails", "socket reset", "socket not connected", "socket broken", "socket broken and readable" };
    static const int errors[] = { 0, 0, 0, EBADF, ECONNRESET, ENOTCONN, EIO, 0 };
    static char out[200];
    for (int which = 0; which < 8; which++) for (int bytes = 0; bytes < 3; bytes++) {
        struct job job = { .plain = true, .after = which == 1 ? TALK : which == 0 ? ECHO_NOTIFY : SILENT };
        serve(&job);
        esp_transport_handle_t p = parent(), t = esp_transport_ws_init(p), tcp = esp_transport_tcp_init();
        reset(); wire.answers = true; wire.format = OK;
        esp_transport_connect(t, "h", 1, 1);
        reset();
        esp_transport_connect(tcp, "127.0.0.1", PORT, 1000);
        if (which == 0) { char c = 0; esp_transport_write(tcp, &c, 1, 1000); esp_transport_read(tcp, &c, 1, 1000); }
        p->data = tcp->data; p->_get_socket = tcp->_get_socket;
        wire.in_bytes = put_frame(0, 0x88, 1, bytes, 0, bytes);
        int socket_error = errors[which];
        if (which == 3) watch((struct fault){ SELECT, 1, socket_error, -1 }, true);
        else if (which > 3) watch((struct fault){ SELECT, 1, 0, which == 7 ? 2 : 1 }, true);
        else watch((struct fault){ NONE }, false);
        say("close of %d bytes, %s", bytes, names[which]);
        int n = esp_transport_read(t, out, 100, 200);
        say("  read %d, opcode %x", n, esp_transport_ws_get_read_opcode(t));
        unwatch();
        if (which > 3 && which < 7) {
            /* The same with the error found on the socket. */
            for (int pending = 0; pending < 2; pending++) {
                extern int fault_pending;
                fault_pending = pending ? socket_error : 0;
                watch((struct fault){ SELECT, 1, 0, 1 }, true);
                say("  poll with error %d: %d", fault_pending, esp_transport_ws_poll_connection_closed(t, 200));
                unwatch();
                fault_pending = 0;
            }
        }
        show_frames();
        esp_transport_destroy(tcp);
        served(NULL);
        p->data = NULL;
        esp_transport_destroy(t); esp_transport_destroy(p);
    }
    say("no socket: %d", esp_transport_ws_poll_connection_closed(NULL, 10));
}

void test_ws(void)
{
    handshakes();
    writing();
    reading();
    noise();
    starve();
    run(ends, NULL, 8192);
}
