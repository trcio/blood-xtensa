/* What item.blood takes from C, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "esp_transport_internal.h"

#define IS(name, value) _Static_assert((name) == (value), #name)
#define AT(type, field, offset) _Static_assert(offsetof(type, field) == (offset), #type "." #field)
typedef struct esp_transport_item_t item_t;
AT(item_t, port, 0); AT(item_t, scheme, 4); AT(item_t, data, 8); AT(item_t, _connect, 12); AT(item_t, _read, 16);
AT(item_t, _write, 20); AT(item_t, _close, 24); AT(item_t, _poll_read, 28); AT(item_t, _poll_write, 32);
AT(item_t, _destroy, 36); AT(item_t, _connect_async, 40); AT(item_t, _parent_transfer, 44); AT(item_t, _get_socket, 48);
AT(item_t, foundation, 56); AT(item_t, next.stqe_next, 60); IS(sizeof(item_t), 64);
AT(esp_foundation_transport_t, error_handle, 0); IS(sizeof(esp_foundation_transport_t), 4);
AT(esp_transport_error_storage, esp_tls_err_h_base.last_error, 0); IS(sizeof(esp_tls_last_error_t), 12);
AT(esp_transport_error_storage, sock_errno, 12); IS(sizeof(esp_transport_error_storage), 16);
IS(ERR_TCP_TRANSPORT_NO_MEM, -3); IS(ERR_TCP_TRANSPORT_CONNECTION_FAILED, -2);
IS(ERR_TCP_TRANSPORT_CONNECTION_CLOSED_BY_FIN, -1); IS(ERR_TCP_TRANSPORT_CONNECTION_TIMEOUT, 0);
IS(sizeof(((struct timeval *)0)->tv_sec), 8); AT(struct timeval, tv_usec, 8); IS(sizeof(((struct timeval *)0)->tv_usec), 4);
