/* What wifi_default.blood takes from C, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "esp_wifi.h"
#include "esp_netif.h"
#include "esp_private/wifi.h"

#define IS(name, value) _Static_assert((name) == (value), #name)
#define AT(type, field, offset) _Static_assert(offsetof(type, field) == (offset), #type "." #field)
IS(WIFI_IF_STA, 0); IS(WIFI_IF_AP, 1); IS(WIFI_IF_MAX, 3);
IS(WIFI_EVENT_STA_START, 2); IS(WIFI_EVENT_STA_STOP, 3); IS(WIFI_EVENT_STA_CONNECTED, 4); IS(WIFI_EVENT_STA_DISCONNECTED, 5);
IS(WIFI_EVENT_AP_START, 12); IS(WIFI_EVENT_AP_STOP, 13); IS(IP_EVENT_STA_GOT_IP, 0);
AT(esp_netif_config_t, base, 0); AT(esp_netif_config_t, driver, 4); AT(esp_netif_config_t, stack, 8); IS(sizeof(esp_netif_config_t), 12);
IS(sizeof(esp_netif_driver_ifconfig_t), 16); AT(esp_netif_inherent_config_t, flags, 0); IS(sizeof(esp_netif_inherent_config_t), 40);
IS(ESP_NETIF_DHCP_CLIENT, 1); IS(ESP_NETIF_DHCP_SERVER, 2); IS(ESP_ERR_INVALID_STATE, 0x103);
