/* What transport.blood takes from C, checked by the compiler that builds IDF. ports/transport_internal/layout.c has the
 * structures. The list's own is private to transport.c. */
#include "esp_transport_internal.h"

#define IS(name, value) _Static_assert((name) == (value), #name)
STAILQ_HEAD(head, esp_transport_item_t);
_Static_assert(offsetof(struct head, stqh_last) == 4 && sizeof(struct head) == 8, "the list");
IS(ESP_TLS_ERR_TYPE_SYSTEM, 1); IS(ESP_FAIL, -1); IS(ESP_ERR_INVALID_ARG, 0x102); IS(ESP_ERR_NO_MEM, 0x101);
IS(ESP_ERR_ESP_TLS_FAILED_CONNECT_TO_HOST, 0x8004); IS(ESP_ERR_ESP_TLS_CONNECTION_TIMEOUT, 0x8006);
IS(ESP_ERR_ESP_TLS_TCP_CLOSED_FIN, 0x8008);
IS(ESP_ERR_TCP_TRANSPORT_CONNECTION_TIMEOUT, 0xE001); IS(ESP_ERR_TCP_TRANSPORT_CONNECTION_CLOSED_BY_FIN, 0xE002);
IS(ESP_ERR_TCP_TRANSPORT_CONNECTION_FAILED, 0xE003); IS(ESP_ERR_TCP_TRANSPORT_NO_MEM, 0xE004);
