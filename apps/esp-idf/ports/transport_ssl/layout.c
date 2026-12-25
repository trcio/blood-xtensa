/* What transport_ssl.blood takes from C, checked by the compiler that builds IDF. ports/transport_internal/layout.c has
 * the transports' own structures. transport_esp_tls_t is private to transport_ssl.c, so nothing here can hold the port
 * to it; no other file reads one. */
#include <errno.h>
#include "../esp_tls/config_layout.h"
#include "../esp_tls/sockets_layout.h"
#include "esp_transport_ssl.h"
#include "esp_transport_internal.h"

IS(EAGAIN, 11);
_Static_assert(offsetof(esp_tls_last_error_t, last_error) == 0, "tcp_connect stores the error first");
#ifdef CONFIG_ESP_TLS_CLIENT_SESSION_TICKETS
IS(ESP_TRANSPORT_SESSION_TICKET_INIT, 0); IS(ESP_TRANSPORT_SESSION_TICKET_SAVE, 1);
IS(ESP_TRANSPORT_SESSION_TICKET_USE, 2); IS(ESP_TRANSPORT_SESSION_TICKET_FREE, 3);
#endif
