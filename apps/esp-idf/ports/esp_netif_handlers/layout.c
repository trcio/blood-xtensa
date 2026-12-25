/* The C types and constants esp_netif_handlers.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "esp_netif.h"
#include "esp_netif_private.h"

#define IS(name, value) _Static_assert((name) == (value), #name)
#define AT(type, field, offset) _Static_assert(offsetof(type, field) == (offset), #type "." #field)
IS(ESP_NETIF_DHCP_CLIENT, 1); IS(ESP_NETIF_DHCP_INIT, 0); IS(ESP_NETIF_DHCP_STOPPED, 2); IS(ESP_NETIF_IP_EVENT_GOT_IP, 1);
IS(sizeof(esp_netif_dhcp_status_t), 4); IS(sizeof(esp_netif_flags_t), 4);
IS(sizeof(esp_netif_ip_info_t), 12); AT(esp_netif_ip_info_t, ip, 0); AT(esp_netif_ip_info_t, netmask, 4); AT(esp_netif_ip_info_t, gw, 8);
IS(sizeof(ip_event_got_ip_t), 20); AT(ip_event_got_ip_t, esp_netif, 0); AT(ip_event_got_ip_t, ip_info, 4); AT(ip_event_got_ip_t, ip_changed, 16);
IS(sizeof(esp_ip6_addr_t), 20); IS(sizeof(ip_event_add_ip6_t), 24); AT(ip_event_add_ip6_t, addr, 0); AT(ip_event_add_ip6_t, preferred, 20);
