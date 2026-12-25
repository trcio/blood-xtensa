/* What the cases share: calls that can be made to fail, and a server to talk to. */
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <stdarg.h>
#include <stdlib.h>
#include <sys/random.h>
#include <sys/socket.h>
#include "support.h"
#include "esp_heap_caps.h"
#include "esp_random.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "mbedtls/ctr_drbg.h"
#include "mbedtls/entropy.h"
#include "mbedtls/error.h"
#include "mbedtls/ssl.h"
#ifdef CONFIG_MBEDTLS_SSL_PROTO_TLS1_3
#include "psa/crypto.h"
#endif

void say(const char *format, ...)
{
    va_list list;
    va_start(list, format);
    printf("= ");
    vprintf(format, list);
    printf("\n");
    va_end(list);
}

uint32_t crc(const void *data, size_t bytes)
{
    uint32_t c = ~0u;
    for (const uint8_t *p = data; bytes--; p++) {
        c ^= *p;
        for (int i = 0; i < 8; i++) c = c >> 1 ^ (c & 1 ? 0xEDB88320 : 0);
    }
    return ~c;
}

static struct { TaskHandle_t task; struct fault fault; int count; bool traces; } watched;

void watch(struct fault fault, bool traces)
{
    watched.fault = fault; watched.count = 0; watched.traces = traces;
    watched.task = xTaskGetCurrentTaskHandle();
}
int unwatch(void) { watched.task = NULL; return watched.count; }

static bool here(void) { return watched.task && watched.task == xTaskGetCurrentTaskHandle(); }
static bool fails(enum call call)
{
    if (!here() || watched.fault.call != call) return false;
    if (++watched.count != watched.fault.at && watched.fault.at != -1) return false;
    if (watched.fault.error) errno = watched.fault.error;
    return true;
}
#define TRACE(...) do { if (here() && watched.traces) { say("  " __VA_ARGS__); } } while (0)

void *__real_heap_caps_malloc_default(size_t bytes);
void *__wrap_heap_caps_malloc_default(size_t bytes) { return fails(ALLOCATION) ? NULL : __real_heap_caps_malloc_default(bytes); }
void *__real_heap_caps_calloc(size_t n, size_t bytes, uint32_t caps);
void *__wrap_heap_caps_calloc(size_t n, size_t bytes, uint32_t caps) { return fails(ALLOCATION) ? NULL : __real_heap_caps_calloc(n, bytes, caps); }

/* The same bytes in every run. */
ssize_t __real_getrandom(void *out, size_t bytes, unsigned flags);
ssize_t __wrap_getrandom(void *out, size_t bytes, unsigned flags)
{
    static uint32_t seed = 12345;
    if (!here()) return __real_getrandom(out, bytes, flags);
    if (fails(RANDOM)) return -1;
    for (size_t i = 0; i < bytes; i++) { seed = seed * 1103515245 + 12345; ((uint8_t *)out)[i] = seed >> 16; }
    return bytes;
}

/* NAME.test is this chip, v6.test it by IPv6, odd.test in a family nobody has, and none.test nowhere. */
int __real_lwip_getaddrinfo(const char *host, const char *service, const struct addrinfo *hints, struct addrinfo **found);
int __wrap_lwip_getaddrinfo(const char *host, const char *service, const struct addrinfo *hints, struct addrinfo **found)
{
    TRACE("getaddrinfo(%s, %d, %d)", host, hints->ai_family, hints->ai_socktype);
    size_t n = strlen(host);
    if (!strcmp(host, "none.test")) { *found = NULL; return EAI_FAIL; }
    if (!strcmp(host, "empty.test")) { *found = NULL; return 0; }
    bool is_test = n > 5 && !strcmp(host + n - 5, ".test");
    int answer = __real_lwip_getaddrinfo(!is_test ? host : strcmp(host, "v6.test") ? "127.0.0.1" : "::1", service, hints, found);
    if (answer == 0 && !strcmp(host, "odd.test")) (*found)->ai_family = 99;
    return answer;
}
int __real_lwip_socket(int family, int type, int protocol);
int __wrap_lwip_socket(int family, int type, int protocol)
{
    TRACE("socket(%d, %d, %d)", family, type, protocol);
    return fails(SOCKET) ? -1 : __real_lwip_socket(family, type, protocol);
}
int __real_lwip_connect(int fd, const struct sockaddr *to, socklen_t bytes);
int __wrap_lwip_connect(int fd, const struct sockaddr *to, socklen_t bytes)
{
    TRACE("connect(family %d, port %d, %d bytes)", to->sa_family, ntohs(((const struct sockaddr_in *)to)->sin_port), (int)bytes);
    return fails(CONNECT) ? -1 : __real_lwip_connect(fd, to, bytes);
}
int __real_lwip_setsockopt(int fd, int level, int name, const void *value, socklen_t bytes);
int __wrap_lwip_setsockopt(int fd, int level, int name, const void *value, socklen_t bytes)
{
    /* A timeval's last word is padding. */
    TRACE("setsockopt(%x, %x, %d bytes, %08lx)", level, name, (int)bytes, (unsigned long)crc(value, bytes == 16 ? 12 : bytes));
    return fails(SET_OPTION) ? -1 : __real_lwip_setsockopt(fd, level, name, value, bytes);
}
int fault_pending; /* the error SO_ERROR finds, for a fault of SELECT's */
int __real_lwip_getsockopt(int fd, int level, int name, void *value, socklen_t *bytes);
int __wrap_lwip_getsockopt(int fd, int level, int name, void *value, socklen_t *bytes)
{
    TRACE("getsockopt(%x, %x, %d bytes)", level, name, (int)*bytes);
    if (fails(GET_OPTION)) {
        if (watched.fault.mode < 0) return -1;
        *(int *)value = watched.fault.error;
        return 0;
    }
    if (here() && fault_pending) { *(int *)value = fault_pending; return 0; }
    return __real_lwip_getsockopt(fd, level, name, value, bytes);
}
int __real_select(int n, fd_set *read, fd_set *write, fd_set *error, struct timeval *limit);
int __wrap_select(int n, fd_set *read, fd_set *write, fd_set *error, struct timeval *limit)
{
    if (here() && watched.traces) {
        if (limit) say("  select(%s%s%s, %ld.%06ld)", read ? "r" : "", write ? "w" : "", error ? "e" : "", (long)limit->tv_sec, (long)limit->tv_usec);
        else say("  select(%s%s%s, for ever)", read ? "r" : "", write ? "w" : "", error ? "e" : "");
    }
    if (fails(SELECT)) {
        if (watched.fault.mode < 0) return -1;
        if (watched.fault.mode < 2) { if (read) FD_ZERO(read); if (write) FD_ZERO(write); }
        if (watched.fault.mode == 0) { if (error) FD_ZERO(error); return 0; }
        return watched.fault.mode;
    }
    return __real_select(n, read, write, error, limit);
}
int __real_fcntl(int fd, int command, int value);
int __wrap_fcntl(int fd, int command, int value)
{
    TRACE("fcntl(%d, %x)", command, value);
    return fails(CONTROL) ? -1 : __real_fcntl(fd, command, value);
}

static struct { void (*f)(void *); void *argument; SemaphoreHandle_t done; unsigned left; } running;
static void runner(void *stack)
{
    running.f(running.argument);
    unwatch();
    running.left = uxTaskGetStackHighWaterMark(NULL);
    xSemaphoreGive(running.done);
    vTaskDelete(NULL);
}
unsigned run(void (*f)(void *), void *argument, unsigned stack)
{
    if (!running.done) running.done = xSemaphoreCreateBinary();
    running.f = f; running.argument = argument;
    if (xTaskCreatePinnedToCore(runner, "case", stack, NULL, 5, NULL, 0) != pdPASS) { say("no task"); return 0; }
    xSemaphoreTake(running.done, portMAX_DELAY);
    vTaskDelay(2); /* the idle task frees the stack */
    return stack - running.left;
}
size_t heap_now(void) { return heap_caps_get_free_size(MALLOC_CAP_DEFAULT); }

/* The server. */

static struct {
    int listener, fd, shook, sent, answer;
    struct job job;
    SemaphoreHandle_t start, done;
    mbedtls_entropy_context entropy;
    mbedtls_ctr_drbg_context random;
} server;

static int wire_send(void *context, const unsigned char *data, size_t bytes)
{
    struct wire w = server.job.wire;
    if ((w.kind == CUT || w.kind == STALL) && server.sent + (int)bytes > w.at) bytes = w.at - server.sent;
    if (bytes == 0) { if (w.kind == CUT) shutdown(server.fd, SHUT_RDWR); return MBEDTLS_ERR_SSL_TIMEOUT; }
    if (w.kind == FLIP && w.at >= server.sent && w.at < server.sent + (int)bytes) ((unsigned char *)data)[w.at - server.sent] ^= 0x40;
    int n = send(server.fd, data, bytes, 0);
    if (n > 0) server.sent += n;
    return n < 0 ? MBEDTLS_ERR_SSL_TIMEOUT : n;
}
static int wire_receive(void *context, unsigned char *data, size_t bytes)
{
    int n = recv(server.fd, data, bytes, 0);
    return n < 0 ? MBEDTLS_ERR_SSL_TIMEOUT : n;
}

static void talk(mbedtls_ssl_context *ssl)
{
    static unsigned char buffer[1024];
    if (server.job.after == SILENT) { recv(server.fd, buffer, 1, 0); return; }
    if (server.job.after == TALK) {
        for (int i = 0; i < 1024; i++) buffer[i] = i * 7;
        for (int i = 0; i < 3; i++) if (ssl) mbedtls_ssl_write(ssl, buffer, 700); else send(server.fd, buffer, 700, 0);
        return;
    }
    while (true) { /* every byte back, until a message that ends in a 0 */
        int n = ssl ? mbedtls_ssl_read(ssl, buffer, sizeof(buffer)) : recv(server.fd, buffer, sizeof(buffer), 0);
        if (n <= 0) return;
        for (int at = 0; at < n; ) {
            int m = ssl ? mbedtls_ssl_write(ssl, buffer + at, n - at) : send(server.fd, buffer + at, n - at, 0);
            if (m <= 0) return;
            at += m;
        }
        if (buffer[n - 1] == 0) return;
    }
}

static void serve_tls(void)
{
    static mbedtls_ssl_context ssl;
    static mbedtls_ssl_config conf;
    static mbedtls_x509_crt cert, ca;
    static mbedtls_pk_context key;
    static const char *alpn[2];
    const struct job *job = &server.job;
    mbedtls_ssl_init(&ssl); mbedtls_ssl_config_init(&conf); mbedtls_x509_crt_init(&cert); mbedtls_x509_crt_init(&ca); mbedtls_pk_init(&key);
    mbedtls_ssl_config_defaults(&conf, MBEDTLS_SSL_IS_SERVER, MBEDTLS_SSL_TRANSPORT_STREAM, MBEDTLS_SSL_PRESET_DEFAULT);
    mbedtls_ssl_conf_rng(&conf, mbedtls_ctr_drbg_random, &server.random);
    if (job->version) { mbedtls_ssl_conf_min_tls_version(&conf, job->version); mbedtls_ssl_conf_max_tls_version(&conf, job->version); }
    else mbedtls_ssl_conf_max_tls_version(&conf, MBEDTLS_SSL_VERSION_TLS1_2);
    mbedtls_ssl_conf_authmode(&conf, job->ca ? MBEDTLS_SSL_VERIFY_REQUIRED : MBEDTLS_SSL_VERIFY_NONE);
    if (job->ca) { mbedtls_x509_crt_parse(&ca, (const uint8_t *)job->ca, strlen(job->ca) + 1); mbedtls_ssl_conf_ca_chain(&conf, &ca, NULL); }
    if (job->cert) {
        mbedtls_x509_crt_parse(&cert, (const uint8_t *)job->cert, strlen(job->cert) + 1);
        mbedtls_pk_parse_key(&key, (const uint8_t *)job->key, strlen(job->key) + 1, NULL, 0, mbedtls_ctr_drbg_random, &server.random);
        mbedtls_ssl_conf_own_cert(&conf, &cert, &key);
    }
#ifdef MBEDTLS_SSL_HANDSHAKE_WITH_PSK_ENABLED
    if (job->psk) mbedtls_ssl_conf_psk(&conf, (const uint8_t *)job->psk, strlen(job->psk), (const uint8_t *)"hint", 4);
#endif
    if (job->alpn) { alpn[0] = job->alpn; mbedtls_ssl_conf_alpn_protocols(&conf, alpn); }
    server.answer = mbedtls_ssl_setup(&ssl, &conf);
    mbedtls_ssl_set_bio(&ssl, NULL, wire_send, wire_receive, NULL);
    if (server.answer == 0) server.answer = mbedtls_ssl_handshake(&ssl);
    server.shook = server.sent;
    if (server.answer == 0) {
        talk(&ssl);
        if (job->after != ECHO_DROP) mbedtls_ssl_close_notify(&ssl);
    } else if (job->wire.kind == STALL) { char c; recv(server.fd, &c, 1, 0); }
    mbedtls_ssl_free(&ssl); mbedtls_ssl_config_free(&conf); mbedtls_x509_crt_free(&cert); mbedtls_x509_crt_free(&ca); mbedtls_pk_free(&key);
}

static void server_task(void *argument)
{
    while (true) {
        xSemaphoreTake(server.start, portMAX_DELAY);
        server.sent = 0; server.answer = 0;
        server.fd = accept(server.listener, NULL, NULL);
        if (server.fd >= 0) {
            struct timeval limit = { .tv_sec = 20 };
            setsockopt(server.fd, SOL_SOCKET, SO_RCVTIMEO, &limit, sizeof(limit));
            if (server.job.wire.kind == GARBAGE) {
                char c[64];
                recv(server.fd, c, sizeof(c), 0);
                send(server.fd, "HTTP/1.1 400 Bad Request\r\n\r\n", 28, 0);
            } else if (server.job.wire.kind == HANG_UP) { char c[600]; recv(server.fd, c, sizeof(c), 0); }
            else if (server.job.plain) talk(NULL);
            else serve_tls();
            shutdown(server.fd, SHUT_WR);
            char c[64];
            for (int i = 0; i < 100 && recv(server.fd, c, sizeof(c), 0) > 0; i++) { }
            close(server.fd);
        }
        xSemaphoreGive(server.done);
    }
}

void serve(const struct job *job) { server.job = *job; server.fd = -1; xSemaphoreGive(server.start); }
int handshake_bytes(void) { return server.shook; }
int served(int *sent)
{
    if (!xSemaphoreTake(server.done, pdMS_TO_TICKS(200))) {
        if (server.fd < 0) { /* the client never came, so this one does */
            struct sockaddr_in at = { .sin_family = AF_INET, .sin_port = htons(PORT), .sin_addr.s_addr = htonl(INADDR_LOOPBACK) };
            int fd = socket(AF_INET, SOCK_STREAM, 0);
            connect(fd, (struct sockaddr *)&at, sizeof(at));
            close(fd);
        }
        xSemaphoreTake(server.done, portMAX_DELAY);
    }
    if (sent) *sent = server.sent;
    return server.answer;
}

void server_start(void)
{
#ifdef CONFIG_MBEDTLS_SSL_PROTO_TLS1_3
    psa_crypto_init();
#endif
    mbedtls_entropy_init(&server.entropy); mbedtls_ctr_drbg_init(&server.random);
    mbedtls_ctr_drbg_seed(&server.random, mbedtls_entropy_func, &server.entropy, NULL, 0);
    server.start = xSemaphoreCreateBinary(); server.done = xSemaphoreCreateBinary();
    struct sockaddr_in at = { .sin_family = AF_INET, .sin_port = htons(PORT), .sin_addr.s_addr = htonl(INADDR_ANY) };
    server.listener = socket(AF_INET, SOCK_STREAM, 0);
    int one = 1;
    setsockopt(server.listener, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));
    if (bind(server.listener, (struct sockaddr *)&at, sizeof(at)) || listen(server.listener, 2)) say("no server: %d", errno);
    xTaskCreatePinnedToCore(server_task, "server", 10240, NULL, 6, NULL, portNUM_PROCESSORS - 1);
}
