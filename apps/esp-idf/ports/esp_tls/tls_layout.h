/* What tls.blood takes from C, for each port that has a copy of it: a symbol for each offset that depends on mbedTLS's options,
 * whose address is the offset. They are weak, as every such port's layout.c defines them. */
#pragma once
#include <stddef.h>
#include "esp_tls.h"
#include "esp_tls_private.h"
#ifndef IS
#define IS(name, value) _Static_assert((name) == (value), #name)
#define AT(type, field, offset) _Static_assert(offsetof(type, field) == (offset), #type "." #field)
#endif
#define NUMBER(name, value) __asm__ volatile(".weak " #name "\n.set " #name ", %0" :: "i"(value))

#define TAIL(field) (offsetof(struct esp_tls, field) - offsetof(struct esp_tls, sockfd))
IS(TAIL(read), 4); IS(TAIL(write), 8); IS(TAIL(conn_state), 12); IS(TAIL(rset), 16); IS(TAIL(wset), 24); IS(TAIL(is_tls), 32);
IS(TAIL(role), 36); IS(TAIL(error_handle), 40);
IS(ESP_TLS_INIT, 0); IS(ESP_TLS_CONNECTING, 1); IS(ESP_TLS_HANDSHAKE, 2); IS(ESP_TLS_FAIL, 3); IS(ESP_TLS_DONE, 4);
IS(ESP_TLS_CLIENT, 0); IS(ESP_TLS_SERVER, 1);
IS(ESP_TLS_ERR_TYPE_SYSTEM, 1); IS(ESP_TLS_ERR_TYPE_MBEDTLS, 2); IS(ESP_TLS_ERR_TYPE_MBEDTLS_CERT_FLAGS, 3); IS(ESP_TLS_ERR_TYPE_ESP, 4);
_Static_assert(offsetof(mbedtls_net_context, fd) == 0 && sizeof(mbedtls_net_context) == 4, "server_fd is one word");

__attribute__((used)) static void tls_numbers(void)
{
    NUMBER(blood_tls_tail, offsetof(struct esp_tls, sockfd));
    NUMBER(blood_tls_bytes, sizeof(struct esp_tls));
    NUMBER(blood_tls_server_fd, offsetof(struct esp_tls, server_fd));
}
