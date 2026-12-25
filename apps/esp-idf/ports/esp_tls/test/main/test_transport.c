/* The transports' tables and lists, and the TCP and TLS ones over real sockets. */
#include <errno.h>
#include <math.h>
#include <stdlib.h>
#include <sys/socket.h>
#include "support.h"
#include "esp_tls.h"
#include "esp_transport.h"
#include "esp_transport_internal.h"
#include "esp_transport_ssl.h"
#include "esp_transport_tcp.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

/* A transport that says what it is asked. */
static int on_connect(esp_transport_handle_t t, const char *host, int port, int ms) { say("  connect(%s, %d, %d)", host, port, ms); return 11; }
static int on_connect_async(esp_transport_handle_t t, const char *host, int port, int ms) { say("  connect_async(%s, %d, %d)", host, port, ms); return 12; }
static int on_read(esp_transport_handle_t t, char *b, int n, int ms) { say("  read(%d, %d, %d)", b != NULL, n, ms); return 13; }
static int on_write(esp_transport_handle_t t, const char *b, int n, int ms) { say("  write(%d, %d, %d)", b != NULL, n, ms); return 14; }
static int on_close(esp_transport_handle_t t) { say("  close"); return 15; }
static int on_poll_read(esp_transport_handle_t t, int ms) { say("  poll_read(%d)", ms); return 16; }
static int on_poll_write(esp_transport_handle_t t, int ms) { say("  poll_write(%d)", ms); return 17; }
static int on_destroy(esp_transport_handle_t t) { say("  destroy"); return 18; }
static esp_transport_handle_t on_parent(esp_transport_handle_t t) { say("  parent"); return (void *)19; }
static int on_socket(esp_transport_handle_t t) { return 20; }

static void ask_all(const char *name, esp_transport_handle_t t)
{
    char b[4];
    say("%s: %d %d %d %d %d %d %d", name, esp_transport_connect(t, "h", 1, 2), esp_transport_connect_async(t, "h", 3, 4), esp_transport_read(t, b, 5, 6),
        esp_transport_write(t, b, 7, 8), esp_transport_poll_read(t, 9), esp_transport_poll_write(t, -1), esp_transport_close(t));
    say("%s: socket %d, port %d, errno %d, errors %d, data %p", name, esp_transport_get_socket(t), esp_transport_get_default_port(t), esp_transport_get_errno(t),
        esp_transport_get_error_handle(t) != NULL, esp_transport_get_context_data(t));
}

static void tables(void)
{
    ask_all("nothing", NULL);
    say("nothing: %x %x %x %x %x", esp_transport_set_default_port(NULL, 1), esp_transport_set_context_data(NULL, ""), esp_transport_set_async_connect_func(NULL, on_connect),
        esp_transport_set_parent_transport_func(NULL, on_parent), esp_transport_set_func(NULL, on_connect, on_read, on_write, on_close, on_poll_read, on_poll_write, on_destroy));
    say("nothing: %p %x", esp_transport_get_payload_transport_handle(NULL), esp_transport_destroy(NULL));
    esp_transport_capture_errno(NULL, 1); capture_tcp_transport_error(NULL, 0); esp_transport_set_errors(NULL, NULL);
    esp_transport_handle_t t = esp_transport_init();
    ask_all("empty", t);
    say("empty: %p", esp_transport_get_payload_transport_handle(t));
    esp_transport_capture_errno(t, 1); capture_tcp_transport_error(t, 0); esp_transport_set_errors(t, NULL);
    esp_transport_set_async_connect_func(t, on_connect);
    say("full: %x", esp_transport_set_func(t, on_connect, on_read, on_write, on_close, on_poll_read, on_poll_write, on_destroy));
    say("full: async is %s", t->_connect_async ? "kept" : "gone");
    say("full: itself %d", esp_transport_get_payload_transport_handle(t) == t);
    esp_transport_set_async_connect_func(t, on_connect_async); esp_transport_set_parent_transport_func(t, on_parent);
    esp_transport_set_default_port(t, 8443); esp_transport_set_context_data(t, (void *)0x1234);
    t->_get_socket = on_socket;
    ask_all("full", t);
    say("full: parent %p", esp_transport_get_payload_transport_handle(t));
    t->foundation = esp_transport_init_foundation_transport();
    for (int error = -4; error < 3; error++) {
        esp_transport_get_error_handle(t)->last_error = 77;
        capture_tcp_transport_error(t, error);
        say("error %d: %x, %x", error, esp_transport_get_error_handle(t)->last_error, esp_transport_translate_error(error));
    }
    esp_transport_capture_errno(t, 104);
    say("errno: %d %d", esp_transport_get_errno(t), esp_transport_get_errno(t));
    int storage[4] = { 0x8001, 0x7780, 9, 113 }; /* esp-tls's own, the socket's error last */
    esp_transport_set_errors(t, (void *)storage);
    esp_tls_error_handle_t e = esp_transport_get_error_handle(t);
    say("errors: %x %x %x %d, left %d", e->last_error, e->esp_tls_error_code, e->esp_tls_flags, esp_transport_get_errno(t), storage[3]);
    esp_transport_destroy_foundation_transport(t->foundation);
    esp_transport_destroy_foundation_transport(NULL);
    say("destroyed: %x", esp_transport_destroy(t));

    struct timeval tv;
    static const int limits[] = { 0, 1, 999, 1000, 1001, 123456789, 2147483647, -1, -2, -999, -1000, -1001, -2147483647 - 1 };
    for (int i = 0; i < sizeof(limits) / sizeof(*limits); i++) {
        tv.tv_sec = 5; tv.tv_usec = 6;
        struct timeval *out = esp_transport_utils_ms_to_timeval(limits[i], &tv);
        say("%d ms: %s %lld %ld", limits[i], out == &tv ? "set" : out ? "odd" : "none", (long long)tv.tv_sec, (long)tv.tv_usec);
    }
}

static void lists(void)
{
    esp_transport_list_handle_t list = esp_transport_list_init();
    esp_transport_handle_t a = esp_transport_init(), b = esp_transport_init(), c = esp_transport_init();
    say("empty list: %p %p", esp_transport_list_get_transport(list, NULL), esp_transport_list_get_transport(list, "a"));
    say("added: %x", esp_transport_list_add(list, a, "http"));
    say("added: %x", esp_transport_list_add(list, b, "https"));
    say("added: %x", esp_transport_list_add(list, c, "HTTP"));
    say("refused: %x %x", esp_transport_list_add(NULL, a, "x"), esp_transport_list_add(list, NULL, "x"));
    say("found: %d %d %d %d %d", esp_transport_list_get_transport(list, NULL) == a, esp_transport_list_get_transport(list, "HTTP") == a, esp_transport_list_get_transport(list, "hTTPs") == b,
        esp_transport_list_get_transport(list, "ht") == NULL, esp_transport_list_get_transport(NULL, "http") == NULL);
    say("cleaned: %x", esp_transport_list_clean(list));
    say("cleaned: %p", esp_transport_list_get_transport(list, "http"));
    a = esp_transport_init();
    say("again: %x", esp_transport_list_add(list, a, ""));
    say("again: %d", esp_transport_list_get_transport(list, "") == a);
    say("destroyed: %x", esp_transport_list_destroy(list));
}

/* Every setting, by the words of the connection it goes to. */
static void settings(void)
{
    for (int plain = 0; plain < 2; plain++) {
        esp_transport_handle_t t = plain ? esp_transport_tcp_init() : esp_transport_ssl_init();
        const char *p = (const char *)0x10000000;
        esp_transport_ssl_set_tls_version(t, 2); esp_transport_ssl_set_cert_data(t, p + 1, 0x101); esp_transport_ssl_set_client_cert_data(t, p + 2, 0x102);
        esp_transport_ssl_set_client_key_data(t, p + 3, 0x103); esp_transport_ssl_set_client_key_password(t, p + 4, 0x104);
        esp_transport_ssl_set_addr_family(t, 2); esp_transport_ssl_set_common_name(t, p + 5);
#ifdef CONFIG_ESP_TLS_PSK_VERIFICATION
        esp_transport_ssl_set_psk_key_hint(t, (void *)(p + 6));
#endif
        esp_transport_ssl_set_alpn_protocol(t, (void *)(p + 7)); esp_transport_ssl_set_keep_alive(t, (void *)(p + 8)); esp_transport_ssl_set_interface_name(t, (void *)(p + 9));
#ifdef CONFIG_MBEDTLS_CERTIFICATE_BUNDLE
        esp_transport_ssl_crt_bundle_attach(t, (void *)(p + 10));
#endif
        const uint32_t *words = t->data;
        size_t n = (4 + sizeof(esp_tls_cfg_t) + 12) / 4;
        for (size_t i = 0; i < n; i += 8) say("settings %d: %08lx %08lx %08lx %08lx %08lx %08lx %08lx %08lx", plain, (long)words[i], (long)words[i + 1], (long)words[i + 2], (long)(i + 3 < n ? words[i + 3] : 0),
            (long)(i + 4 < n ? words[i + 4] : 0), (long)(i + 5 < n ? words[i + 5] : 0), (long)(i + 6 < n ? words[i + 6] : 0), (long)(i + 7 < n ? words[i + 7] : 0));
        esp_transport_ssl_set_cert_data_der(t, p + 11, 0x111); esp_transport_ssl_set_client_cert_data_der(t, p + 12, 0x112); esp_transport_ssl_set_client_key_data_der(t, p + 13, 0x113);
        esp_transport_ssl_enable_global_ca_store(t); esp_transport_ssl_skip_common_name_check(t);
        esp_transport_tcp_set_keep_alive(t, (void *)(p + 14)); esp_transport_tcp_set_interface_name(t, (void *)(p + 15));
        for (size_t i = 0; i < n; i++) say("setting %d.%d: %08lx", plain, (int)i, (long)words[i]);
#ifdef CONFIG_ESP_TLS_CLIENT_SESSION_TICKETS
        static const int operations[] = { 0, 2, 1, 2, 3, 2, 9 };
        for (int i = 0; i < 7; i++) say("ticket %d: %x", operations[i], esp_transport_ssl_session_ticket_operation(t, operations[i]));
#endif
        say("socket %d", esp_transport_get_socket(t));
        say("close %d", esp_transport_close(t));
        say("destroy %x", esp_transport_destroy(t));
    }
    /* None of them minds a transport that isn't there. */
    esp_transport_handle_t empty = esp_transport_init();
    for (int i = 0; i < 2; i++) {
        esp_transport_handle_t t = i ? empty : NULL;
        esp_transport_ssl_set_tls_version(t, 2); esp_transport_ssl_set_cert_data(t, "", 1); esp_transport_ssl_set_cert_data_der(t, "", 1); esp_transport_ssl_enable_global_ca_store(t);
        esp_transport_ssl_skip_common_name_check(t); esp_transport_ssl_set_common_name(t, ""); esp_transport_ssl_set_keep_alive(t, NULL); esp_transport_tcp_set_interface_name(t, NULL);
#ifdef CONFIG_ESP_TLS_CLIENT_SESSION_TICKETS
        say("ticket of nothing: %x", esp_transport_ssl_session_ticket_operation(t, 1));
#endif
    }
    say("nothing in it: %x", esp_transport_destroy(empty));
}

struct trip {
    const char *name;
    bool plain, async;
    struct job job;
    const char *ca;
    int limit;
    struct fault fault;
    bool traces, early;  /* the fault from the connection on, or only after it */
    int port;
};

static void say_errors(const char *name, esp_transport_handle_t t)
{
    esp_tls_error_handle_t e = esp_transport_get_error_handle(t);
    int code = 0, flags = 0;
    esp_err_t last = esp_tls_get_and_clear_last_error(e, &code, &flags);
    say("%s: last error %x, mbedTLS %x, flags %x, errno %d", name, last, code, flags, esp_transport_get_errno(t));
}

static void traveller(void *argument)
{
    struct trip *v = argument;
    int limit = v->limit ? v->limit : 15000;
    esp_transport_handle_t t = v->plain ? esp_transport_tcp_init() : esp_transport_ssl_init();
    if (v->ca) esp_transport_ssl_set_cert_data(t, v->ca, strlen(v->ca));
    watch(v->early ? v->fault : (struct fault){ NONE }, v->traces);
    int answer, port = v->port ? v->port : PORT;
    if (v->async) { int n = 0; do { answer = esp_transport_connect_async(t, "host.test", port, limit); } while (answer == 0 && ++n < 100000); }
    else answer = esp_transport_connect(t, "host.test", port, limit);
    say("%s: connect %d", v->name, answer);
    say_errors(v->name, t);
    if (answer >= 0) {
        if (!v->early) watch(v->fault, v->traces);
        static char out[3000], in[3000];
        for (int i = 0; i < sizeof(out); i++) out[i] = i * 13 | 1;
        say("  socket %s", esp_transport_get_socket(t) >= 0 ? "open" : "none");
        if (v->job.after <= ECHO_DROP) {
            say("  poll %d %d", esp_transport_poll_write(t, 1000), esp_transport_poll_read(t, 0));
            for (int bytes = 1; bytes <= 3000; bytes = bytes * 7 + 3) {
                int n = esp_transport_write(t, out, bytes, limit), got = 0, m = 0;
                while (got < n && (m = esp_transport_read(t, in + got, sizeof(in) - got, limit)) > 0) got += m;
                say("  wrote %d of %d, read %d, %s", n, bytes, got, got && !memcmp(in, out, got) ? "the same" : "not the same");
                if (m <= 0) { say("  last read %d", m); say_errors("  read", t); break; }
            }
            char c = 0;
            say("  end: wrote %d", esp_transport_write(t, &c, 1, limit));
            for (int i = 0; i < 3; i++) say("  end: read %d", esp_transport_read(t, in, 1, limit));
            say_errors("  end", t);
        } else if (v->job.after == TALK) {
            int got = 0, m, polled;
            vTaskDelay(20);
            while ((polled = esp_transport_poll_read(t, limit)) > 0 && (m = esp_transport_read(t, in + got, got + 333 < 2100 ? 333 : 2100 - got, limit)) > 0) if ((got += m) >= 2100) break;
            say("  heard %d, %08lx", got, (long)crc(in, got));
        } else {
            say("  nothing said: %d", esp_transport_read(t, in, 10, 50));
            say("  nothing said: %d", esp_transport_poll_read(t, 50));
            say_errors("  silence", t);
        }
    }
    unwatch();
    for (int i = 0; i < 2; i++) say("  close %d", esp_transport_close(t));
    say("  socket %d", esp_transport_get_socket(t));
    say("  destroy %x", esp_transport_destroy(t));
}
static void go(struct trip v)
{
    if (!v.port) serve(&v.job);
    unsigned stack = run(traveller, &v, 12288);
    if (!v.port) served(NULL);
    NOTE("%s: %u bytes of stack", v.name, stack);
}
#define GO(...) go((struct trip){ __VA_ARGS__ })
#define TLS .ca = PEM(ca), .job.cert = PEM(server), .job.key = PEM(server_key)
#define TCP .plain = true, .job.plain = true

static void trips(void)
{
    GO("TCP", TCP, .traces = true);
    GO("TLS", TLS, .traces = true);
    GO("TCP by steps", TCP, .async = true);
    GO("TLS by steps", TLS, .async = true);
    GO("TCP, server talks", TCP, .job.after = TALK);
    GO("TLS, server talks", TLS, .job.after = TALK);
    GO("TCP, silence", TCP, .job.after = SILENT);
    GO("TLS, silence", TLS, .job.after = SILENT);
    GO("TLS, dropped", TLS, .job.after = ECHO_DROP);
    int whole = handshake_bytes(); /* a record of data begins there */
    GO("TLS, no CA", .job.cert = PEM(server), .job.key = PEM(server_key));
    GO("TLS, another CA", .ca = PEM(otherca), .job.cert = PEM(server), .job.key = PEM(server_key));
    GO("TLS, expired", .ca = PEM(ca), .job.cert = PEM(expired), .job.key = PEM(server_key));
    GO("TLS, expired, by steps", .ca = PEM(ca), .job.cert = PEM(expired), .job.key = PEM(server_key), .async = true);
    GO("TLS, held up", TLS, .limit = 400, .job.wire = { STALL, 300 });
    GO("TLS, data held up", TLS, .limit = 400, .job.wire = { STALL, whole + 9 });
    GO("TLS, data cut", TLS, .limit = 400, .job.wire = { CUT, whole + 9 });
    GO("TLS, data changed", TLS, .limit = 400, .job.wire = { FLIP, whole + 20 });
    GO("TLS, not TLS", .ca = PEM(ca), .job.wire = { GARBAGE });
    GO("TCP, nobody there", .plain = true, .port = 4999);
    GO("TLS, nobody there", .ca = PEM(ca), .port = 4999);
#define FAILS(what, kind, ...) GO(what, kind, .fault = { __VA_ARGS__ }, .traces = true)
    FAILS("TCP, first poll fails", TCP, SELECT, 1, EBADF, -1);
    FAILS("TCP, socket broken", TCP, SELECT, 1, 0, 1);
    FAILS("TCP, socket broken with data", TCP, SELECT, 3, 0, 1);
    FAILS("TCP, no room to write", TCP, SELECT, 3, 0, 0);
    FAILS("TCP, nothing to read", TCP, SELECT, 4, 0, 0);
    FAILS("TCP, read poll fails", TCP, SELECT, 4, EBADF, -1);
    FAILS("TLS, socket broken", TLS, SELECT, 1, 0, 1);
    FAILS("TLS, no room to write", TLS, SELECT, 3, 0, 0);
    FAILS("TLS, nothing to read", TLS, SELECT, 4, 0, 0);
    FAILS("TLS, read poll fails", TLS, SELECT, 4, EBADF, -1);
    GO("TCP, connect fails", TCP, .fault = { SELECT, 1, EBADF, -1 }, .early = true, .traces = true);
}

static void starve(void)
{
    for (int kind = 0; kind < 2; kind++) for (int at = 1; at <= 5; at++) {
        size_t before = heap_now();
        watch((struct fault){ ALLOCATION, at }, false);
        esp_transport_handle_t t = kind ? esp_transport_tcp_init() : esp_transport_ssl_init();
        int n = unwatch();
        say("transport %d without its allocation %d of %d: %s", kind, at, n, t ? "made" : "none");
        esp_transport_destroy(t);
        say("  lost %d", (int)(before - heap_now()));
    }
    for (int at = 1; at <= 3; at++) {
        watch((struct fault){ ALLOCATION, at }, false);
        esp_transport_list_handle_t list = esp_transport_list_init();
        esp_transport_handle_t t = esp_transport_init();
        esp_err_t added = esp_transport_list_add(list, t, "scheme");
        unwatch();
        say("list without its allocation %d: %d %d %x", at, list != NULL, t != NULL, added);
        if (list && !added) esp_transport_list_destroy(list);
        else { free(list); esp_transport_destroy(t); }
    }
}

void test_transport(void)
{
    tables();
    lists();
    settings();
    starve();
    trips();
}
