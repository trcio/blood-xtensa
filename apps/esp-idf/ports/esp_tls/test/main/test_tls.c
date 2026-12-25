/* esp-tls: what it asks of the socket, what it refuses, and that nothing gets past it. */
#include <errno.h>
#include <stdlib.h>
#include <sys/socket.h>
#include "support.h"
#include "esp_crt_bundle.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_tls.h"
#include "esp_tls_crypto.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "mbedtls/ssl_ciphersuites.h"

esp_err_t set_client_config(const char *hostname, size_t bytes, esp_tls_cfg_t *cfg, esp_tls_t *tls);
void esp_tls_internal_event_tracker_capture(esp_tls_error_handle_t h, uint32_t type, int code);
esp_tls_error_handle_t esp_tls_internal_event_tracker_create(void);
void esp_tls_internal_event_tracker_destroy(esp_tls_error_handle_t h);
uint64_t esp_tls_get_platform_time(void);

extern const uint8_t ca_der_start[] asm("_binary_ca_der_start"), ca_der_end[] asm("_binary_ca_der_end");

#ifndef CONFIG_ESP_TLS_CLIENT_SESSION_TICKETS
typedef void esp_tls_client_session_t;
#endif
struct visit {
    const char *name, *host;
    int port;
    struct job job;
    esp_tls_cfg_t cfg;
    int expected;       /* 1 connects; anything else must not */
    bool quiet, steps;  /* only the verdict; or by esp_tls_conn_new_async */
    struct fault fault;
    bool traces;
    int accepted;
    esp_tls_client_session_t *kept;
};
static int wrong;

static void say_errors(const char *name, esp_tls_t *tls, bool has_tls)
{
    esp_tls_error_handle_t errors = NULL;
    esp_tls_conn_state_t state = 99;
    int code = -1, flags = -1, socket_error = -1;
    esp_err_t a = esp_tls_get_error_handle(tls, &errors), b = esp_tls_get_conn_state(tls, &state);
    esp_tls_get_and_clear_error_type(errors, ESP_TLS_ERR_TYPE_SYSTEM, &socket_error);
    esp_err_t last = esp_tls_get_and_clear_last_error(errors, &code, &flags);
    say("%s: %x %x state %d, last error %x, mbedTLS -%x, flags %x, socket %d, then %x", name, a, b, state, last, code, flags, socket_error,
        esp_tls_get_and_clear_last_error(errors, NULL, NULL));
}

/* A connection that doesn't block says so for as long as nothing is there, which takes as many turns as it takes. */
static int read_now(esp_tls_t *tls, void *to, size_t bytes)
{
    int n;
    while ((n = esp_tls_conn_read(tls, to, bytes)) == ESP_TLS_ERR_SSL_WANT_READ) vTaskDelay(1);
    return n;
}
static bool echo(esp_tls_t *tls, size_t bytes)
{
    uint8_t *data = malloc(bytes), *back = malloc(bytes);
    for (size_t i = 0; i < bytes; i++) data[i] = (i * 31 + bytes) | 1;
    size_t out = 0, in = 0;
    /* The server gives back each piece before it takes the next one. */
    while (in < bytes) {
        if (out < bytes) {
            size_t part = bytes - out < 5000 ? bytes - out : 5000;
            int n = esp_tls_conn_write(tls, data + out, part);
            if (n <= 0) { say("  write of %d answers %d", (int)part, n); break; }
            out += n;
        }
        while (in < out) {
            int n = read_now(tls, back + in, out - in);
            if (n <= 0) { say("  read answers %d", n); goto end; }
            in += n;
        }
    }
end:;
    bool same = in == bytes && !memcmp(data, back, bytes);
    free(data); free(back);
    return same;
}

static void visitor(void *argument)
{
    struct visit *v = argument;
    esp_tls_t *tls = esp_tls_init();
    if (!tls) { say("%s: no esp_tls_init", v->name); return; }
    watch(v->fault, v->traces);
    const char *host = v->host ? v->host : "host.test";
    int answer, steps = 0;
    if (v->steps) { do { answer = esp_tls_conn_new_async(host, strlen(host), v->port ? v->port : PORT, &v->cfg, tls); } while (answer == 0 && ++steps < 100000); }
    else answer = esp_tls_conn_new_sync(host, strlen(host), v->port ? v->port : PORT, &v->cfg, tls);
    if (v->fault.call != ALLOCATION) unwatch();
    v->accepted = answer == 1;
    if (v->accepted != (v->expected == 1)) { wrong++; if (!v->quiet) say("%s: WRONG, answer %d", v->name, answer); }
    if (v->quiet) { esp_tls_conn_destroy(tls); return; }
    say("%s: answers %d", v->name, answer);
    if (answer != 1) say_errors(v->name, tls, true);
    if (answer == 1 && v->job.after <= ECHO_DROP) {
        say("  echo 1: %d, 100: %d, 9000: %d, available %d", echo(tls, 1), echo(tls, 100), echo(tls, 9000), (int)esp_tls_get_bytes_avail(tls));
        const mbedtls_ssl_context *ssl = esp_tls_get_ssl_context(tls);
        if (!v->cfg.is_plain_tcp) say("  %s, ALPN %s, cipher %s", mbedtls_ssl_get_version(ssl), mbedtls_ssl_get_alpn_protocol(ssl) ?: "none", mbedtls_ssl_get_ciphersuite(ssl));
#ifdef CONFIG_ESP_TLS_CLIENT_SESSION_TICKETS
        if (v->kept == (void *)1) v->kept = esp_tls_get_client_session(tls);
#endif
        uint8_t last = 0, c;
        int n = esp_tls_conn_write(tls, &last, 1);
        int m = read_now(tls, &c, 1);
        errno = 0;
        int end = read_now(tls, &c, 1);
        say("  last write %d, read %d, end %d", n, m, end);
        if (end) say_errors("  after the end", tls, true);
    }
    int fd = -2;
    esp_err_t has = esp_tls_get_conn_sockfd(tls, &fd);
    say("  socket %x %s", has, fd >= 0 ? "open" : "none");
    say("  destroyed: %d", esp_tls_conn_destroy(tls));
}

static unsigned most_stack;
static void visit(struct visit v, bool has_server)
{
    if (has_server) serve(&v.job);
    size_t before = heap_now();
    unsigned stack = run(visitor, &v, 12288);
    int sent = 0, answer = has_server ? served(&sent) : 0;
    if (stack > most_stack) most_stack = stack;
    if (!v.quiet) NOTE("%s: %u bytes of stack, server answered -%x after %d bytes", v.name, stack, -answer, sent);
    vTaskDelay(1);
    long lost = (long)before - (long)heap_now();
    if (lost > 200 && !v.quiet) NOTE("%s: %ld bytes of heap less", v.name, lost);
    if (v.kept && v.kept != (void *)1 && v.cfg.is_plain_tcp) say("odd");
}

#define SERVER(c) .cert = PEM(c), .key = PEM(server_key)
#define CA_PEM(c) .cacert_buf = (const uint8_t *)PEM(c), .cacert_bytes = PEM_BYTES(c)
#define VISIT(...) visit((struct visit){ __VA_ARGS__ }, true)
#define VISIT_NOBODY(...) visit((struct visit){ __VA_ARGS__ }, false)
#define LIMIT .timeout_ms = 15000

static esp_err_t attach_nothing(void *conf) { say("  attach called"); return ESP_OK; }
static esp_err_t attach_ca(void *conf)
{
    static mbedtls_x509_crt ca;
    mbedtls_x509_crt_init(&ca);
    mbedtls_x509_crt_parse(&ca, (const uint8_t *)PEM(ca), PEM_BYTES(ca));
    mbedtls_ssl_conf_ca_chain(conf, &ca, NULL);
    return ESP_FAIL; /* nobody looks */
}

static void certificates(void)
{
    VISIT("good", .job = { SERVER(server) }, .cfg = { CA_PEM(ca), LIMIT }, .expected = 1, .traces = true);
    VISIT("good, EC key", .job = { .cert = PEM(ecserver), .key = PEM(ecserver_key) }, .cfg = { CA_PEM(ca), LIMIT }, .expected = 1);
    VISIT("good, by steps", .job = { SERVER(server) }, .cfg = { CA_PEM(ca), LIMIT, .non_block = true }, .expected = 1, .steps = true);
    VISIT("good, no blocking, waited for", .job = { SERVER(server) }, .cfg = { CA_PEM(ca), LIMIT, .non_block = true }, .expected = 1);
    VISIT("good, no end", .job = { SERVER(server), .after = ECHO_DROP }, .cfg = { CA_PEM(ca), LIMIT }, .expected = 1);
    VISIT("good, IPv4 asked for", .job = { SERVER(server) }, .cfg = { CA_PEM(ca), LIMIT, .addr_family = ESP_TLS_AF_INET }, .expected = 1, .traces = true);
    VISIT("DER CA", .job = { SERVER(server) }, .cfg = { .cacert_buf = ca_der_start, .cacert_bytes = ca_der_end - ca_der_start, LIMIT }, .expected = 1);
    VISIT("wildcard name", .host = "a.wild.test", .job = { SERVER(server) }, .cfg = { CA_PEM(ca), LIMIT }, .expected = 1);
    VISIT("wildcard, two deep", .host = "a.b.wild.test", .job = { SERVER(server) }, .cfg = { CA_PEM(ca), LIMIT });
    VISIT("expired", .job = { SERVER(expired) }, .cfg = { CA_PEM(ca), LIMIT });
    VISIT("not valid yet", .job = { SERVER(future) }, .cfg = { CA_PEM(ca), LIMIT });
    VISIT("another name", .job = { SERVER(wrongname) }, .cfg = { CA_PEM(ca), LIMIT });
    VISIT("another host", .host = "other.test", .job = { SERVER(server) }, .cfg = { CA_PEM(ca), LIMIT });
    VISIT("by address", .host = "127.0.0.1", .job = { SERVER(server) }, .cfg = { CA_PEM(ca), LIMIT });
    VISIT("another CA", .job = { SERVER(strangers) }, .cfg = { CA_PEM(ca), LIMIT });
    VISIT("another CA of the same name", .job = { SERVER(forged) }, .cfg = { CA_PEM(ca), LIMIT });
    VISIT("signed by itself", .job = { SERVER(selfsigned) }, .cfg = { CA_PEM(ca), LIMIT });
    VISIT("a client's certificate", .job = { SERVER(clientonly) }, .cfg = { CA_PEM(ca), LIMIT });
    VISIT("expired and another name", .host = "other.test", .job = { SERVER(expired) }, .cfg = { CA_PEM(ca), LIMIT });

    VISIT("name set, any host", .host = "127.0.0.1", .job = { SERVER(server) }, .cfg = { CA_PEM(ca), LIMIT, .common_name = "host.test" }, .expected = 1);
    VISIT("another name set", .job = { SERVER(server) }, .cfg = { CA_PEM(ca), LIMIT, .common_name = "other.test" });
    VISIT("names skipped", .host = "other.test", .job = { SERVER(server) }, .cfg = { CA_PEM(ca), LIMIT, .skip_common_name = true }, .expected = 1);
    VISIT("names skipped, expired", .job = { SERVER(expired) }, .cfg = { CA_PEM(ca), LIMIT, .skip_common_name = true });
    VISIT("names skipped, another CA", .job = { SERVER(strangers) }, .cfg = { CA_PEM(ca), LIMIT, .skip_common_name = true });

    VISIT("bundle without a CA", .job = { SERVER(server) }, .cfg = { .crt_bundle_attach = attach_nothing, LIMIT });
    VISIT("bundle with the CA", .job = { SERVER(server) }, .cfg = { .crt_bundle_attach = attach_ca, LIMIT }, .expected = 1);
    VISIT("bundle before the CA", .job = { SERVER(server) }, .cfg = { .crt_bundle_attach = attach_nothing, CA_PEM(ca), LIMIT });
#ifdef CONFIG_MBEDTLS_CERTIFICATE_BUNDLE
    VISIT("IDF's bundle", .job = { SERVER(server) }, .cfg = { .crt_bundle_attach = esp_crt_bundle_attach, LIMIT });
#endif
}

static void settings(void)
{
    static char part[4096];
    VISIT("no CA read", .job = { SERVER(server) }, .cfg = { .cacert_buf = (const uint8_t *)"rubbish", .cacert_bytes = 8, LIMIT });
    snprintf(part, sizeof(part), "%s-----BEGIN CERTIFICATE-----\nAAAA\n-----END CERTIFICATE-----\n", PEM(ca));
    VISIT("one CA of two read", .job = { SERVER(server) }, .cfg = { .cacert_buf = (const uint8_t *)part, .cacert_bytes = strlen(part) + 1, LIMIT }, .expected = 1);
    snprintf(part, sizeof(part), "%s%s", PEM(otherca), PEM(ca));
    VISIT("two CAs", .job = { SERVER(server) }, .cfg = { .cacert_buf = (const uint8_t *)part, .cacert_bytes = strlen(part) + 1, LIMIT }, .expected = 1);
#ifndef CONFIG_ESP_TLS_SKIP_SERVER_CERT_VERIFY
    VISIT("nothing to check by", .job = { SERVER(server) }, .cfg = { LIMIT });
#else
    VISIT("nothing to check by, allowed", .job = { SERVER(strangers) }, .cfg = { LIMIT }, .expected = 1);
#endif

    say("global store: %p", esp_tls_get_global_ca_store());
    VISIT("empty global store", .job = { SERVER(server) }, .cfg = { .use_global_ca_store = true, LIMIT });
    say("global store: %x", esp_tls_set_global_ca_store(NULL, 3));
    say("global store: %x", esp_tls_set_global_ca_store((const uint8_t *)"rubbish", 8));
    say("global store: %d", esp_tls_get_global_ca_store() != NULL);
    for (int i = 0; i < 2; i++) say("global store: %x", esp_tls_init_global_ca_store());
    say("global store: %d", esp_tls_get_global_ca_store() != NULL);
    VISIT("global store without a CA", .job = { SERVER(server) }, .cfg = { .use_global_ca_store = true, LIMIT });
    snprintf(part, sizeof(part), "%s-----BEGIN CERTIFICATE-----\nAAAA\n-----END CERTIFICATE-----\n", PEM(ca));
    say("global store: %x", esp_tls_set_global_ca_store((const uint8_t *)PEM(otherca), PEM_BYTES(otherca)));
    VISIT("global store, another CA", .job = { SERVER(server) }, .cfg = { .use_global_ca_store = true, LIMIT });
    say("global store: %x", esp_tls_set_global_ca_store((const uint8_t *)part, strlen(part) + 1));
    for (int i = 0; i < 2; i++) VISIT("global store", .job = { SERVER(server) }, .cfg = { .use_global_ca_store = true, LIMIT }, .expected = 1);
    VISIT("global store before the CA", .job = { SERVER(server) }, .cfg = { .use_global_ca_store = true, CA_PEM(otherca), LIMIT }, .expected = 1);
    esp_tls_free_global_ca_store(); esp_tls_free_global_ca_store();
    say("global store: %p", esp_tls_get_global_ca_store());

    static const char *one[] = { "one", NULL }, *two[] = { "two", "one", NULL }, *none[] = { "three", NULL };
    static char long_name[300];
    memset(long_name, 'x', 299);
    static const char *too_long[] = { long_name, NULL };
    VISIT("ALPN", .job = { SERVER(server), .alpn = "one" }, .cfg = { CA_PEM(ca), LIMIT, .alpn_protos = one }, .expected = 1);
    VISIT("ALPN of two", .job = { SERVER(server), .alpn = "one" }, .cfg = { CA_PEM(ca), LIMIT, .alpn_protos = two }, .expected = 1);
    VISIT("ALPN in vain", .job = { SERVER(server), .alpn = "one" }, .cfg = { CA_PEM(ca), LIMIT, .alpn_protos = none });
    VISIT("ALPN too long", .job = { SERVER(server) }, .cfg = { CA_PEM(ca), LIMIT, .alpn_protos = too_long });

    static const int gcm[] = { MBEDTLS_TLS_ECDHE_RSA_WITH_AES_128_GCM_SHA256, 0 }, ec[] = { MBEDTLS_TLS_ECDHE_ECDSA_WITH_AES_128_GCM_SHA256, 0 }, empty[] = { 0 };
    VISIT("one cipher", .job = { SERVER(server) }, .cfg = { CA_PEM(ca), LIMIT, .ciphersuites_list = gcm }, .expected = 1);
    VISIT("a cipher in vain", .job = { SERVER(server) }, .cfg = { CA_PEM(ca), LIMIT, .ciphersuites_list = ec });
    VISIT("an empty list of ciphers", .job = { SERVER(server) }, .cfg = { CA_PEM(ca), LIMIT, .ciphersuites_list = empty }, .expected = 1);
    const int *all = esp_tls_get_ciphersuites_list();
    int n = 0;
    while (all[n]) n++;
    say("%d ciphers, %lx", n, (unsigned long)crc(all, n * 4));

    VISIT("TLS 1.2 only", .job = { SERVER(server) }, .cfg = { CA_PEM(ca), LIMIT, .tls_version = ESP_TLS_VER_TLS_1_2 }, .expected = 1);
#ifdef CONFIG_MBEDTLS_SSL_PROTO_TLS1_3
    VISIT("TLS 1.3 from a server without", .job = { SERVER(server) }, .cfg = { CA_PEM(ca), LIMIT, .tls_version = ESP_TLS_VER_TLS_1_3 });
    VISIT("TLS 1.3 only", .job = { SERVER(server), .version = MBEDTLS_SSL_VERSION_TLS1_3 }, .cfg = { CA_PEM(ca), LIMIT, .tls_version = ESP_TLS_VER_TLS_1_3 }, .expected = 1);
    VISIT("TLS 1.3, expired", .job = { SERVER(expired), .version = MBEDTLS_SSL_VERSION_TLS1_3 }, .cfg = { CA_PEM(ca), LIMIT, .tls_version = ESP_TLS_VER_TLS_1_3 });
    VISIT("TLS 1.3, another name", .job = { SERVER(wrongname), .version = MBEDTLS_SSL_VERSION_TLS1_3 }, .cfg = { CA_PEM(ca), LIMIT });
#else
    VISIT("TLS 1.3, not built", .job = { SERVER(server) }, .cfg = { CA_PEM(ca), LIMIT, .tls_version = ESP_TLS_VER_TLS_1_3 }, .expected = 1);
#endif
    VISIT("no such version", .job = { SERVER(server) }, .cfg = { CA_PEM(ca), LIMIT, .tls_version = 3 });

#define CLIENT(c, k) .clientcert_buf = (const uint8_t *)PEM(c), .clientcert_bytes = PEM_BYTES(c), .clientkey_buf = (const uint8_t *)PEM(k), .clientkey_bytes = PEM_BYTES(k)
#define SEALED(word) CLIENT(client, client_sealed_key), .clientkey_password = (const uint8_t *)word, .clientkey_password_len = strlen(word)
    VISIT("client's certificate", .job = { SERVER(server), .ca = PEM(ca) }, .cfg = { CA_PEM(ca), LIMIT, CLIENT(client, client_key) }, .expected = 1);
    VISIT("client's certificate, sealed key", .job = { SERVER(server), .ca = PEM(ca) }, .cfg = { CA_PEM(ca), LIMIT, SEALED("secret") }, .expected = 1);
    VISIT("sealed key, wrong password", .job = { SERVER(server), .ca = PEM(ca) }, .cfg = { CA_PEM(ca), LIMIT, SEALED("Secret") });
    VISIT("sealed key, no password", .job = { SERVER(server), .ca = PEM(ca) }, .cfg = { CA_PEM(ca), LIMIT, CLIENT(client, client_sealed_key) });
    VISIT("no client's certificate", .job = { SERVER(server), .ca = PEM(ca) }, .cfg = { CA_PEM(ca), LIMIT });
    VISIT("a client the server doesn't know", .job = { SERVER(server), .ca = PEM(ca) }, .cfg = { CA_PEM(ca), LIMIT, CLIENT(badclient, badclient_key) });
    VISIT("another's key", .job = { SERVER(server), .ca = PEM(ca) }, .cfg = { CA_PEM(ca), LIMIT, CLIENT(client, badclient_key) });
    VISIT("client's certificate alone", .job = { SERVER(server) }, .cfg = { CA_PEM(ca), LIMIT, .clientcert_buf = (const uint8_t *)PEM(client), .clientcert_bytes = PEM_BYTES(client) });
    VISIT("client's key alone", .job = { SERVER(server) }, .cfg = { CA_PEM(ca), LIMIT, .clientkey_buf = (const uint8_t *)PEM(client_key), .clientkey_bytes = PEM_BYTES(client_key) });
    VISIT("unreadable client's certificate", .job = { SERVER(server) }, .cfg = { CA_PEM(ca), LIMIT, .clientcert_buf = (const uint8_t *)"x", .clientcert_bytes = 2, .clientkey_buf = (const uint8_t *)"x", .clientkey_bytes = 2 });

    static const psk_hint_key_t psk = { .key = (const uint8_t *)"sesame", .key_size = 6, .hint = "hint" }, bad = { .key = (const uint8_t *)"Sesame", .key_size = 6, .hint = "hint" };
#ifdef CONFIG_ESP_TLS_PSK_VERIFICATION
    VISIT("shared key", .job = { .psk = "sesame" }, .cfg = { .psk_hint_key = &psk, LIMIT }, .expected = 1);
    VISIT("another shared key", .job = { .psk = "sesame" }, .cfg = { .psk_hint_key = &bad, LIMIT });
#else
    VISIT("shared key, not built", .job = { .psk = "sesame" }, .cfg = { .psk_hint_key = &psk, LIMIT });
    (void)bad;
#endif
    VISIT("shared key, server with a certificate", .job = { SERVER(strangers) }, .cfg = { .psk_hint_key = &psk, LIMIT });
    VISIT("secure element", .job = { SERVER(server) }, .cfg = { CA_PEM(ca), LIMIT, .use_secure_element = true });
    VISIT("DS peripheral", .job = { SERVER(server) }, .cfg = { CA_PEM(ca), LIMIT, .ds_data = part });
    VISIT("ECDSA peripheral", .job = { SERVER(server) }, .cfg = { CA_PEM(ca), LIMIT, .use_ecdsa_peripheral = true });

#ifdef CONFIG_ESP_TLS_CLIENT_SESSION_TICKETS
    struct visit first = { "session kept", .job = { SERVER(server) }, .cfg = { CA_PEM(ca), LIMIT }, .expected = 1, .kept = (void *)1 };
    serve(&first.job);
    run(visitor, &first, 12288);
    served(NULL);
    say("session: %d", first.kept > (esp_tls_client_session_t *)1);
    /* The server keeps no sessions, so this is a whole handshake. Without a CA there is nobody to vouch for it. */
    VISIT("session offered", .job = { SERVER(server) }, .cfg = { CA_PEM(ca), LIMIT, .client_session = first.kept }, .expected = 1);
    VISIT("session offered, no CA", .job = { SERVER(server) }, .cfg = { .client_session = first.kept, LIMIT });
    VISIT("session offered, stranger", .job = { SERVER(strangers) }, .cfg = { CA_PEM(ca), LIMIT, .client_session = first.kept });
    esp_tls_free_client_session(first.kept);
    esp_tls_free_client_session(NULL);
    say("session of nothing: %p", esp_tls_get_client_session(NULL));
#endif
}

/* A handshake cut short, held up or changed at any one byte the server sends is no connection. The errors differ with the keys of the
 * day, so only the verdicts count. */
static void wires(void)
{
    int handshake = 0;
    struct visit v = { "whole", .job = { SERVER(server), .after = SILENT }, .cfg = { CA_PEM(ca), LIMIT }, .expected = 1, .quiet = true };
    serve(&v.job);
    run(visitor, &v, 12288);
    served(NULL);
    handshake = handshake_bytes();
    NOTE("the server's part of a handshake is %d bytes", handshake);
    esp_log_level_set("*", ESP_LOG_NONE);
    int cuts = 0, flips = 0, accepted = 0;
    for (int at = 0; at < handshake; at += at < 200 || at > handshake - 60 ? 7 : 61, cuts++) {
        v.name = "cut"; v.expected = 0; v.job.wire = (struct wire){ CUT, at };
        serve(&v.job); run(visitor, &v, 12288); served(NULL);
        accepted += v.accepted;
    }
    for (int at = 0; at < handshake; at += at < 100 || at > handshake - 60 ? 3 : 37, flips++) {
        v.name = "flip"; v.job.wire = (struct wire){ FLIP, at }; v.cfg.timeout_ms = 1500;
        serve(&v.job); run(visitor, &v, 12288); served(NULL);
        if (v.accepted) say("flip at %d accepted", at);
        accepted += v.accepted;
    }
    esp_log_level_set("*", CONFIG_LOG_DEFAULT_LEVEL);
    NOTE("%d cuts, %d flips", cuts, flips);
    say("cuts and flips accepted: %d", accepted);
    VISIT("cut at 0", .job = { SERVER(server), .wire = { CUT, 0 } }, .cfg = { CA_PEM(ca), LIMIT });
    VISIT("cut in a record", .job = { SERVER(server), .wire = { CUT, 40 } }, .cfg = { CA_PEM(ca), LIMIT });
    VISIT("cut in the certificate", .job = { SERVER(server), .wire = { CUT, 300 } }, .cfg = { CA_PEM(ca), LIMIT });
    VISIT("changed certificate", .job = { SERVER(server), .wire = { FLIP, 400 } }, .cfg = { CA_PEM(ca), LIMIT });
    VISIT("not TLS", .job = { .wire = { GARBAGE } }, .cfg = { CA_PEM(ca), LIMIT });
    VISIT("hangs up", .job = { .wire = { HANG_UP } }, .cfg = { CA_PEM(ca), LIMIT });
    VISIT("held up", .job = { SERVER(server), .wire = { STALL, 300 } }, .cfg = { CA_PEM(ca), .timeout_ms = 400 });
    VISIT("held up, no blocking", .job = { SERVER(server), .wire = { STALL, 300 } }, .cfg = { CA_PEM(ca), .timeout_ms = 400, .non_block = true });
    VISIT("changed data", .job = { SERVER(server), .wire = { FLIP, handshake + 20 } }, .cfg = { CA_PEM(ca), LIMIT }, .expected = 1);
    VISIT("cut data", .job = { SERVER(server), .wire = { CUT, handshake + 20 } }, .cfg = { CA_PEM(ca), LIMIT }, .expected = 1);
}

static void sockets(void)
{
#define PLAIN .job = { .plain = true }, .cfg = { .is_plain_tcp = true, LIMIT }
    static tls_keep_alive_cfg_t alive = { true, 5, 6, 7 }, dead = { false, 5, 6, 7 };
    static struct ifreq nameless = { "" };
    VISIT("plain", PLAIN, .expected = 1, .traces = true);
    VISIT("plain, dropped", .job = { .plain = true, .after = ECHO_DROP }, .cfg = { .is_plain_tcp = true, LIMIT }, .expected = 1);
    VISIT("plain, by steps", .job = { .plain = true }, .cfg = { .is_plain_tcp = true, LIMIT, .non_block = true }, .expected = 1, .steps = true, .traces = true);
    VISIT("plain, default limit", .job = { .plain = true }, .cfg = { .is_plain_tcp = true, .timeout_ms = 0 }, .expected = 1, .traces = true);
    VISIT("plain, odd limit", .job = { .plain = true }, .cfg = { .is_plain_tcp = true, .timeout_ms = 1234567 }, .expected = 1, .traces = true);
    VISIT("plain, kept alive", .job = { .plain = true }, .cfg = { .is_plain_tcp = true, LIMIT, .keep_alive_cfg = &alive }, .expected = 1, .traces = true);
    VISIT("plain, not kept alive", .job = { .plain = true }, .cfg = { .is_plain_tcp = true, LIMIT, .keep_alive_cfg = &dead, .if_name = &nameless }, .expected = 1, .traces = true);
    VISIT("steps, short limit", .job = { SERVER(server) }, .cfg = { CA_PEM(ca), .timeout_ms = 1, .non_block = true }, .expected = 1, .steps = true);
    VISIT("steps, no limit", .job = { SERVER(server) }, .cfg = { CA_PEM(ca), .timeout_ms = -1, .non_block = true }, .expected = 1, .steps = true);
    VISIT_NOBODY("no such host", .host = "none.test", .cfg = { CA_PEM(ca), LIMIT }, .traces = true);
    VISIT_NOBODY("no address", .host = "empty.test", .cfg = { CA_PEM(ca), LIMIT }, .traces = true);
    VISIT_NOBODY("odd family", .host = "odd.test", .cfg = { CA_PEM(ca), LIMIT }, .traces = true);
    VISIT_NOBODY("no IPv6 there", .host = "v6.test", .cfg = { CA_PEM(ca), LIMIT, .addr_family = ESP_TLS_AF_INET6 }, .traces = true);
    VISIT_NOBODY("nobody listens", .port = 4999, .cfg = { CA_PEM(ca), LIMIT }, .traces = true);
    VISIT_NOBODY("nobody listens, by steps", .port = 4999, .cfg = { CA_PEM(ca), LIMIT, .non_block = true }, .steps = true, .traces = true);
    VISIT_NOBODY("no interface", .cfg = { CA_PEM(ca), LIMIT, .if_name = &(struct ifreq){ "xy9" } }, .traces = true);

    /* The first ones never get as far as the server. */
#define FAILS(what, ...) VISIT_NOBODY(what, .cfg = { CA_PEM(ca), LIMIT, .keep_alive_cfg = &alive }, .fault = { __VA_ARGS__ }, .traces = true)
    FAILS("socket fails", SOCKET, 1, ENFILE);
    FAILS("receive limit fails", SET_OPTION, 1, EINVAL);
    FAILS("send limit fails", SET_OPTION, 2, EINVAL);
    FAILS("keep-alive fails", SET_OPTION, 3, EINVAL);
    FAILS("keep-alive's idle fails", SET_OPTION, 4, EINVAL);
    FAILS("keep-alive's interval fails", SET_OPTION, 5, EINVAL);
    FAILS("keep-alive's count fails", SET_OPTION, 6, EINVAL);
    FAILS("flags can't be read", CONTROL, 1, EBADF);
    FAILS("flags can't be set", CONTROL, 2, EBADF);
    FAILS("connect fails", CONNECT, 1, ENETUNREACH);
#undef FAILS
#define FAILS(what, ...) VISIT(what, .job = { .wire = { HANG_UP } }, .cfg = { CA_PEM(ca), LIMIT, .keep_alive_cfg = &alive }, .fault = { __VA_ARGS__ }, .traces = true)
    FAILS("select fails", SELECT, 1, EBADF, -1);
    FAILS("connect times out", SELECT, 1, 0, 0);
    FAILS("error can't be read", GET_OPTION, 1, EBADF, -1);
    FAILS("refused late", GET_OPTION, 1, ECONNREFUSED, 1);
}

static void urls(void *argument)
{
    static const char *urls[] = { "http://none.test", "https://none.test/a?b#c", "HTTPS://none.test:99/", "ftp://none.test/", "none.test", "http://", "http://odd.test:4433/x",
        "http://none.test:65535", "http://u:p@none.test/", "http://[::1]/", "" };
    esp_tls_cfg_t cfg = { .is_plain_tcp = true, .timeout_ms = 500 };
    watch((struct fault){ CONNECT, -1, ECONNREFUSED }, true);
    for (int i = 0; i < sizeof(urls) / sizeof(*urls); i++) {
        esp_tls_t *tls = esp_tls_init();
        say("url %s", urls[i]);
        say("url: %d", esp_tls_conn_http_new_sync(urls[i], &cfg, tls));
        say_errors("url", tls, false);
        esp_tls_conn_destroy(tls);
    }
    static const char *here[] = { "http://host.test", "https://host.test/", "http://host.test:8080/", "ftp://host.test", "host.test", "https://host.test:1/x" };
    for (int i = 0; i < sizeof(here) / sizeof(*here); i++) {
        esp_tls_t *tls = esp_tls_init();
        say("url %s", here[i]);
        say("url: %d", esp_tls_conn_http_new_sync(here[i], &cfg, tls));
        say("url: %d", esp_tls_conn_http_new_async(here[i], &cfg, tls));
        esp_tls_conn_destroy(tls);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
        say("url: %p", esp_tls_conn_http_new(here[i], &cfg));
#pragma GCC diagnostic pop
    }
    unwatch();
}

static void arguments(void)
{
    esp_tls_t *tls = esp_tls_init();
    esp_tls_cfg_t cfg = { .is_plain_tcp = true };
    esp_tls_conn_state_t state = 77;
    int fd = 77, code = 77;
    esp_tls_error_handle_t errors = (void *)77;
    char c;
    esp_err_t a = esp_tls_get_conn_sockfd(tls, &fd), b = esp_tls_get_conn_state(tls, &state);
    say("fresh: %x %d, %x %d", a, fd, b, state);
    say("nothing: %d %d %d %d", esp_tls_conn_new_sync(NULL, 1, 2, &cfg, tls), esp_tls_conn_new_sync("a", 1, 2, NULL, tls), esp_tls_conn_new_sync("a", 1, 2, &cfg, NULL), esp_tls_conn_new_sync("a", -1, 2, &cfg, tls));
    say("nothing: %d %d %d %d", esp_tls_conn_new_async(NULL, 1, 2, &cfg, tls), esp_tls_conn_new_async("a", 1, 2, NULL, tls), esp_tls_conn_new_async("a", 1, 2, &cfg, NULL), esp_tls_conn_new_async("a", -1, 2, &cfg, tls));
    say("nothing: %d %d %d", esp_tls_conn_http_new_sync(NULL, &cfg, tls), esp_tls_conn_http_new_sync("a", NULL, tls), esp_tls_conn_http_new_sync("a", &cfg, NULL));
    say("nothing: %d %d %d", (int)esp_tls_conn_read(NULL, &c, 1), (int)esp_tls_conn_write(NULL, &c, 1), (int)esp_tls_conn_write(tls, NULL, 1));
    say("nothing: %d %d %p", (int)esp_tls_get_bytes_avail(NULL), esp_tls_conn_destroy(NULL), esp_tls_get_ssl_context(NULL));
    say("nothing: %x %x %x %x", esp_tls_get_conn_sockfd(NULL, &fd), esp_tls_get_conn_sockfd(tls, NULL), esp_tls_set_conn_sockfd(NULL, 1), esp_tls_set_conn_sockfd(tls, -1));
    say("nothing: %x %x %x %x %x", esp_tls_get_conn_state(NULL, &state), esp_tls_get_conn_state(tls, NULL), esp_tls_set_conn_state(NULL, 1), esp_tls_set_conn_state(tls, 5), esp_tls_set_conn_state(tls, -1));
    say("nothing: %x %x %x", esp_tls_get_error_handle(NULL, &errors), esp_tls_get_error_handle(tls, NULL), esp_tls_get_and_clear_last_error(NULL, &code, &code));
    say("nothing: %x %x", esp_tls_plain_tcp_connect("a", 1, 2, &cfg, NULL, &fd), esp_tls_plain_tcp_connect("a", 1, 2, &cfg, (void *)&fd, NULL));
    say("nothing: %d %d", esp_tls_server_session_create(NULL, 1, tls), esp_tls_server_session_create((void *)&cfg, 1, NULL));
    esp_tls_server_session_delete(NULL);
    for (int i = 0; i < 5; i++) { a = esp_tls_set_conn_state(tls, i); b = esp_tls_get_conn_state(tls, &state); say("state %d: %x %x %d", i, a, b, state); }
    /* From a state that is over. */
    for (int i = 3; i < 5; i++) { esp_tls_set_conn_state(tls, i); say("state %d: %d", i, esp_tls_conn_new_async("host.test", 9, 1, &cfg, tls)); }
    a = esp_tls_set_conn_sockfd(tls, 50); b = esp_tls_get_conn_sockfd(tls, &fd);
    say("socket: %x %x %d", a, b, fd);
    esp_tls_set_conn_state(tls, 0);
    say("destroyed with no such socket: %d", esp_tls_conn_destroy(tls));

    errors = esp_tls_internal_event_tracker_create();
    for (int type = 0; type < 9; type++) {
        esp_tls_internal_event_tracker_capture(errors, type, 100 + type);
        code = 77;
        a = esp_tls_get_and_clear_error_type(errors, type, &code); b = esp_tls_get_and_clear_error_type(errors, type, &fd);
        say("error of type %d: %x %d, %x %d", type, a, code, b, fd);
    }
    for (int type = 1; type < 5; type++) esp_tls_internal_event_tracker_capture(errors, type, 200 + type);
    esp_tls_internal_event_tracker_capture(NULL, 1, 1);
    int flags;
    a = esp_tls_get_and_clear_last_error(errors, &code, &flags);
    say("errors: %x, %d %d", a, code, flags);
    a = esp_tls_get_and_clear_error_type(errors, 1, &code);
    say("errors: %x %d, %x, %x", a, code, esp_tls_get_and_clear_error_type(errors, 1, NULL), esp_tls_get_and_clear_error_type(NULL, 1, &code));
    esp_tls_internal_event_tracker_destroy(errors); esp_tls_internal_event_tracker_destroy(NULL);

    int64_t before = esp_timer_get_time(), now = esp_tls_get_platform_time(), after = esp_timer_get_time();
    say("time: %d", before <= now && now <= after);

    static uint8_t data[300], hash[20];
    char text[41];
    for (int i = 0; i < 300; i++) data[i] = i;
    for (int n = 0; n < 300; n += n < 70 ? 1 : 57) {
        int answer = esp_crypto_sha1(data, n, hash);
        size_t bytes = 77;
        a = esp_crypto_base64_encode((uint8_t *)text, sizeof(text), &bytes, hash, 20);
        say("SHA-1 of %d: %d %d %d %s", n, answer, a, (int)bytes, text);
    }
    size_t bytes = 77;
    a = esp_crypto_base64_encode((uint8_t *)text, 28, &bytes, hash, 20);
    say("base64 without room: -%x %d", -a, (int)bytes);
}

static void starve(struct visit v, int most)
{
    esp_log_level_set("*", ESP_LOG_NONE);
    int accepted = 0, tried = 0, lost = 0;
    uint32_t steps = 0;
    for (int at = 1; at <= most; at += at < 30 ? 1 : 29, tried++) {
        v.fault = (struct fault){ ALLOCATION, at }; v.quiet = true; v.expected = 1;
        size_t before = heap_now();
        serve(&v.job);
        int w = wrong;
        run(visitor, &v, 12288);
        served(NULL);
        wrong = w;
        vTaskDelay(2);
        if ((long)before - (long)heap_now() > 100) lost++;
        steps = steps * 31 + v.accepted;
        accepted += v.accepted;
        if (v.accepted && !v.job.plain && at < 40) say("%s: accepted without its allocation %d", v.name, at);
    }
    esp_log_level_set("*", CONFIG_LOG_DEFAULT_LEVEL);
    NOTE("%s: %d of %d connect without one allocation, %d lose memory, %lx", v.name, accepted, tried, lost, (unsigned long)steps);
}

/* Both ends are esp-tls's here. */
struct pair { esp_tls_cfg_server_t cfg; int fd; esp_tls_t *tls; int answer; };
static SemaphoreHandle_t server_done;
static int own_listener;
static void own_server(void *argument)
{
    struct pair *p = argument;
    p->fd = accept(own_listener, NULL, NULL);
    p->tls = esp_tls_init();
    p->answer = esp_tls_server_session_create(&p->cfg, p->fd, p->tls);
    if (p->answer == 0) {
        char c[100];
        int n;
        while ((n = esp_tls_conn_read(p->tls, c, sizeof(c))) > 0 && esp_tls_conn_write(p->tls, c, n) == n && c[n - 1]) { }
    }
    shutdown(p->fd, SHUT_WR);
    xSemaphoreGive(server_done);
    vTaskDelete(NULL);
}
static void own_client(void *argument)
{
    struct visit *v = argument;
    esp_tls_t *tls = esp_tls_init();
    int answer = esp_tls_conn_new_sync("host.test", 9, PORT + 1, &v->cfg, tls);
    say("%s: client %d", v->name, answer);
    v->accepted = answer == 1;
    if (answer == 1) { say("  echo %d", echo(tls, 90)); uint8_t c = 0; int n = esp_tls_conn_write(tls, &c, 1), m = esp_tls_conn_read(tls, &c, 1); say("  %d %d %d", n, m, (int)esp_tls_conn_read(tls, &c, 1)); }
    else say_errors("  client", tls, true);
#ifdef CONFIG_ESP_TLS_CLIENT_SESSION_TICKETS
    if (v->kept == (void *)1) v->kept = esp_tls_get_client_session(tls);
#endif
    esp_tls_conn_destroy(tls);
}
static void own(const char *name, esp_tls_cfg_server_t server, esp_tls_cfg_t client, esp_tls_client_session_t **kept)
{
    struct pair p = { .cfg = server };
    struct visit v = { .name = name, .cfg = client, .kept = kept ? (void *)1 : NULL };
    esp_log_level_set("*", ESP_LOG_NONE); /* the two ends' lines would mix */
    xTaskCreatePinnedToCore(own_server, "own", 12288, &p, 6, NULL, portNUM_PROCESSORS - 1);
    run(own_client, &v, 12288);
    xSemaphoreTake(server_done, portMAX_DELAY);
    esp_log_level_set("*", CONFIG_LOG_DEFAULT_LEVEL);
    esp_tls_conn_state_t state = 9;
    esp_tls_get_conn_state(p.tls, &state);
    say("%s: server -%x, state %d", name, -p.answer, state);
    if (p.answer) say_errors("  server", p.tls, true);
    esp_tls_server_session_delete(p.tls);
    close(p.fd);
    if (kept) *kept = v.kept;
    vTaskDelay(2);
}
#ifdef CONFIG_ESP_TLS_SERVER_CERT_SELECT_HOOK
static int select_cert(mbedtls_ssl_context *ssl)
{
    static mbedtls_x509_crt cert;
    static mbedtls_pk_context key;
    if (!cert.version) {
        mbedtls_x509_crt_init(&cert); mbedtls_pk_init(&key);
        mbedtls_x509_crt_parse(&cert, (const uint8_t *)PEM(ecserver), PEM_BYTES(ecserver));
        mbedtls_pk_parse_key(&key, (const uint8_t *)PEM(ecserver_key), PEM_BYTES(ecserver_key), NULL, 0, NULL, NULL);
    }
    return mbedtls_ssl_set_hs_own_cert(ssl, &cert, &key);
}
#endif
static void servers(void)
{
#define OWN(c, k) .servercert_buf = (const uint8_t *)PEM(c), .servercert_bytes = PEM_BYTES(c), .serverkey_buf = (const uint8_t *)PEM(k), .serverkey_bytes = PEM_BYTES(k)
#define GOOD OWN(ecserver, ecserver_key)
    struct sockaddr_in at = { .sin_family = AF_INET, .sin_port = htons(PORT + 1), .sin_addr.s_addr = htonl(INADDR_ANY) };
    own_listener = socket(AF_INET, SOCK_STREAM, 0);
    struct timeval patience = { .tv_sec = 30 }; setsockopt(own_listener, SOL_SOCKET, SO_RCVTIMEO, &patience, sizeof(patience)); /* a client that never comes */
    bind(own_listener, (struct sockaddr *)&at, sizeof(at)); listen(own_listener, 2);
    server_done = xSemaphoreCreateBinary();
    static const char *one[] = { "one", NULL }, *two[] = { "two", NULL };
    own("own server", (esp_tls_cfg_server_t){ GOOD }, (esp_tls_cfg_t){ CA_PEM(ca), LIMIT }, NULL);
    own("own server, another CA", (esp_tls_cfg_server_t){ GOOD }, (esp_tls_cfg_t){ CA_PEM(otherca), LIMIT }, NULL);
    own("own server, client known", (esp_tls_cfg_server_t){ GOOD, CA_PEM(ca) }, (esp_tls_cfg_t){ CA_PEM(ca), LIMIT, CLIENT(client, client_key) }, NULL);
    own("own server, client unknown", (esp_tls_cfg_server_t){ GOOD, CA_PEM(ca) }, (esp_tls_cfg_t){ CA_PEM(ca), LIMIT, CLIENT(badclient, badclient_key) }, NULL);
    own("own server, client nameless", (esp_tls_cfg_server_t){ GOOD, CA_PEM(ca) }, (esp_tls_cfg_t){ CA_PEM(ca), LIMIT }, NULL);
    own("own server, nobody asked", (esp_tls_cfg_server_t){ GOOD }, (esp_tls_cfg_t){ CA_PEM(ca), LIMIT, CLIENT(badclient, badclient_key) }, NULL);
    own("own server, CA unreadable", (esp_tls_cfg_server_t){ GOOD, .cacert_buf = (const uint8_t *)"x", .cacert_bytes = 2 }, (esp_tls_cfg_t){ CA_PEM(ca), LIMIT }, NULL);
    own("own server, ALPN", (esp_tls_cfg_server_t){ GOOD, .alpn_protos = one }, (esp_tls_cfg_t){ CA_PEM(ca), LIMIT, .alpn_protos = one }, NULL);
    own("own server, another ALPN", (esp_tls_cfg_server_t){ GOOD, .alpn_protos = one }, (esp_tls_cfg_t){ CA_PEM(ca), LIMIT, .alpn_protos = two }, NULL);
    own("own server, no certificate", (esp_tls_cfg_server_t){ .userdata = one }, (esp_tls_cfg_t){ CA_PEM(ca), LIMIT }, NULL);
    own("own server, another's key", (esp_tls_cfg_server_t){ OWN(ecserver, client_key) }, (esp_tls_cfg_t){ CA_PEM(ca), LIMIT }, NULL);
    own("own server, unreadable key", (esp_tls_cfg_server_t){ OWN(ecserver, ecserver) }, (esp_tls_cfg_t){ CA_PEM(ca), LIMIT }, NULL);
    own("own server, secure element", (esp_tls_cfg_server_t){ GOOD, .use_secure_element = true }, (esp_tls_cfg_t){ CA_PEM(ca), LIMIT }, NULL);
    own("own server, ECDSA peripheral", (esp_tls_cfg_server_t){ GOOD, .use_ecdsa_peripheral = true }, (esp_tls_cfg_t){ CA_PEM(ca), LIMIT }, NULL);
#ifdef CONFIG_ESP_TLS_SERVER_CERT_SELECT_HOOK
    own("own server, chosen certificate", (esp_tls_cfg_server_t){ .cert_select_cb = select_cert }, (esp_tls_cfg_t){ CA_PEM(ca), LIMIT }, NULL);
#endif
    esp_tls_cfg_server_t cfg = { GOOD };
    for (int i = 0; i < 2; i++) say("tickets: %x", esp_tls_cfg_server_session_tickets_init(&cfg));
#if defined(CONFIG_ESP_TLS_SERVER_SESSION_TICKETS) && defined(CONFIG_ESP_TLS_CLIENT_SESSION_TICKETS)
    esp_tls_client_session_t *session = NULL;
    own("tickets", cfg, (esp_tls_cfg_t){ CA_PEM(ca), LIMIT }, &session);
    say("session: %d", session != NULL);
    own("ticket shown", cfg, (esp_tls_cfg_t){ CA_PEM(ca), LIMIT, .client_session = session }, NULL);
    own("ticket shown, no CA", cfg, (esp_tls_cfg_t){ LIMIT, .client_session = session }, NULL);
    own("ticket shown to another server", (esp_tls_cfg_server_t){ GOOD }, (esp_tls_cfg_t){ LIMIT, .client_session = session }, NULL);
    esp_tls_free_client_session(session);
    say("tickets: %x", esp_tls_cfg_server_session_tickets_init(NULL));
    void *context = cfg.ticket_ctx;
    esp_tls_cfg_server_session_tickets_free(&cfg);
    free(context);
#endif
    esp_tls_cfg_server_session_tickets_free(NULL);
    close(own_listener);
}

void test_tls(void)
{
    arguments();
    run(urls, NULL, 8192);
    certificates();
    settings();
    servers();
    wires();
    starve((struct visit){ "plain without memory", .job = { .plain = true, .after = ECHO_DROP }, .cfg = { .is_plain_tcp = true, LIMIT } }, 0);
    starve((struct visit){ "TLS without memory", .job = { SERVER(server), .after = SILENT }, .cfg = { CA_PEM(ca), LIMIT } }, 400);
    sockets();
    NOTE("most stack in one connection: %u bytes", most_stack);
    say("wrong verdicts: %d", wrong);
}
