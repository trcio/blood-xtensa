/* What transport_ws.blood takes from C, checked by the compiler that builds IDF. ports/transport_internal/layout.c has the
 * transports' own structures. transport_ws_t is private to transport_ws.c, and the port arranges its own. */
#include <stddef.h>
#include <errno.h>
#include "../esp_tls/sockets_layout.h"
#include "esp_transport_ws.h"

AT(esp_transport_ws_config_t, ws_path, 0); AT(esp_transport_ws_config_t, sub_protocol, 4);
AT(esp_transport_ws_config_t, user_agent, 8); AT(esp_transport_ws_config_t, headers, 12);
AT(esp_transport_ws_config_t, auth, 16); AT(esp_transport_ws_config_t, propagate_control_frames, 20);
IS(WS_TRANSPORT_OPCODES_BINARY, 2); IS(WS_TRANSPORT_OPCODES_CLOSE, 8); IS(WS_TRANSPORT_OPCODES_PING, 9);
IS(WS_TRANSPORT_OPCODES_PONG, 10); IS(WS_TRANSPORT_OPCODES_FIN, 0x80); IS(WS_TRANSPORT_OPCODES_NONE, 0x100);
IS(MSG_PEEK, 1); IS(ECONNRESET, 104); IS(ECONNABORTED, 113); IS(ENOTCONN, 128);
