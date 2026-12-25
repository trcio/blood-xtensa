/* What esp_tls.blood takes from C, checked by the compiler that builds IDF. */
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <http_parser.h>
#include "config_layout.h"
#include "sockets_layout.h"
#include "tls_layout.h"

IS(ESP_TLS_AF_UNSPEC, 0); IS(ESP_TLS_AF_INET, 1); IS(ESP_TLS_AF_INET6, 2); IS(AF_UNSPEC, 0); IS(AF_INET, 2); IS(SOCK_STREAM, 1);
#if CONFIG_LWIP_IPV6
IS(AF_INET6, 10); IS(sizeof(struct sockaddr_in6), 28); AT(struct sockaddr_in6, sin6_port, 2); AT(struct sockaddr_in6, sin6_addr, 8);
AT(struct sockaddr_in6, sin6_family, 1);
#else
IS(AF_INET6, 0);
#endif
AT(struct addrinfo, ai_flags, 0); AT(struct addrinfo, ai_family, 4); AT(struct addrinfo, ai_socktype, 8);
AT(struct addrinfo, ai_protocol, 12); AT(struct addrinfo, ai_addr, 20); IS(sizeof(struct addrinfo), 32);
IS(sizeof(struct sockaddr), 16); AT(struct sockaddr_in, sin_port, 2); AT(struct sockaddr_in, sin_addr, 4);
_Static_assert(sizeof(struct sockaddr_storage) <= 28, "the room for an address");
IS(SO_SNDTIMEO, 0x1005); IS(SO_RCVTIMEO, 0x1006); IS(SO_KEEPALIVE, 8); IS(SO_BINDTODEVICE, 0x100B); IS(IPPROTO_TCP, 6);
IS(TCP_KEEPIDLE, 3); IS(TCP_KEEPINTVL, 4); IS(TCP_KEEPCNT, 5); IS(sizeof(struct ifreq), 6); AT(struct ifreq, ifr_name, 0);
AT(tls_keep_alive_cfg_t, keep_alive_enable, 0); AT(tls_keep_alive_cfg_t, keep_alive_idle, 4);
AT(tls_keep_alive_cfg_t, keep_alive_interval, 8); AT(tls_keep_alive_cfg_t, keep_alive_count, 12);
IS(F_GETFL, 3); IS(F_SETFL, 4); IS(O_NONBLOCK, 0x4000); IS(EINPROGRESS, 119);
IS(ESP_ERR_ESP_TLS_CANNOT_RESOLVE_HOSTNAME, 0x8001); IS(ESP_ERR_ESP_TLS_CANNOT_CREATE_SOCKET, 0x8002);
IS(ESP_ERR_ESP_TLS_UNSUPPORTED_PROTOCOL_FAMILY, 0x8003); IS(ESP_ERR_ESP_TLS_FAILED_CONNECT_TO_HOST, 0x8004);
IS(ESP_ERR_ESP_TLS_SOCKET_SETOPT_FAILED, 0x8005); IS(ESP_ERR_ESP_TLS_CONNECTION_TIMEOUT, 0x8006);
IS(ESP_ERR_NOT_SUPPORTED, 0x106); IS(ESP_ERR_INVALID_STATE, 0x103);
IS(UF_SCHEMA, 0); IS(UF_HOST, 1); IS(UF_PORT, 2); IS(UF_MAX, 7); AT(struct http_parser_url, field_data, 4);
IS(sizeof(struct http_parser_url), 32); IS(sizeof(((struct http_parser_url *)0)->field_data[0]), 4);
AT(esp_tls_last_error_t, last_error, 0); AT(esp_tls_last_error_t, esp_tls_error_code, 4); AT(esp_tls_last_error_t, esp_tls_flags, 8);
#ifdef CONFIG_ESP_TLS_SERVER_SESSION_TICKETS
AT(esp_tls_cfg_server_t, ticket_ctx, 40);
__attribute__((used)) static void ticket_number(void) { NUMBER(blood_tls_ticket_bytes, sizeof(esp_tls_server_session_ticket_ctx_t)); }
#endif
