/* What wifi_netif.blood takes from C, checked by the compiler that builds IDF. struct wifi_netif_driver is private to wifi_netif.c. */
#include <stddef.h>
#include "esp_wifi.h"
#include "esp_netif.h"
#include "esp_private/wifi.h"

#define IS(name, value) _Static_assert((name) == (value), #name)
#define AT(type, field, offset) _Static_assert(offsetof(type, field) == (offset), #type "." #field)
AT(esp_netif_driver_base_t, post_attach, 0); AT(esp_netif_driver_base_t, netif, 4); IS(sizeof(esp_netif_driver_base_t), 8);
AT(esp_netif_driver_ifconfig_t, handle, 0); AT(esp_netif_driver_ifconfig_t, transmit, 4); AT(esp_netif_driver_ifconfig_t, transmit_wrap, 8);
AT(esp_netif_driver_ifconfig_t, driver_free_rx_buffer, 12); IS(sizeof(esp_netif_driver_ifconfig_t), 16);
IS(WIFI_IF_STA, 0); IS(WIFI_IF_AP, 1); IS(WIFI_IF_MAX, 3); IS(sizeof(wifi_interface_t), 4);
