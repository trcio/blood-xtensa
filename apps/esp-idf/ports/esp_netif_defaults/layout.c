/* Every value in esp_netif_defaults.blood, checked by the compiler that builds IDF against the macros the C fills its
 * tables from. */
#include <stddef.h>
#include "esp_netif.h"

#define AT(field, offset) _Static_assert(offsetof(esp_netif_inherent_config_t, field) == (offset), #field)
AT(flags, 0); AT(mac, 4); AT(ip_info, 12); AT(get_ip_event, 16); AT(lost_ip_event, 20); AT(if_key, 24); AT(if_desc, 28);
AT(route_prio, 32); AT(bridge_info, 36);
_Static_assert(sizeof(esp_netif_inherent_config_t) == 40, "ten words");
_Static_assert(offsetof(esp_netif_ip_info_t, netmask) == 4 && offsetof(esp_netif_ip_info_t, gw) == 8 && sizeof(esp_netif_ip_info_t) == 12, "esp_netif_ip_info_t");
_Static_assert(ESP_IP4TOADDR(192, 168, 4, 1) == 0x0104A8C0 && ESP_IP4TOADDR(255, 255, 255, 0) == 0x00FFFFFF, "addresses");

/* gcc folds the fields of a constant structure, and of the strings it points at, when it optimizes at all. */
#ifdef __OPTIMIZE__
#define TABLE(name, init, is_flags, got, lost, key, desc, prio) \
    static inline __attribute__((always_inline, used)) void check_##name(void) { \
        const esp_netif_inherent_config_t c = init; \
        if (!(c.flags == (is_flags) && c.get_ip_event == (got) && c.lost_ip_event == (lost) && c.route_prio == (prio) && !c.bridge_info \
              && !__builtin_strcmp(c.if_key, key) && !__builtin_strcmp(c.if_desc, desc))) { \
            extern void __attribute__((error("esp_netif_defaults.blood has other values for " #name))) wrong_##name(void); \
            wrong_##name(); \
        } \
    }
TABLE(sta, ESP_NETIF_INHERENT_DEFAULT_WIFI_STA(), 0x99, 0, 1, "WIFI_STA_DEF", "sta", 100)
TABLE(eth, ESP_NETIF_INHERENT_DEFAULT_ETH(), 0x19, 4, 5, "ETH_DEF", "eth", 50)
#ifdef CONFIG_ESP_WIFI_SOFTAP_SUPPORT
TABLE(ap, ESP_NETIF_INHERENT_DEFAULT_WIFI_AP(), 0x06, 0, 0, "WIFI_AP_DEF", "ap", 10)
#endif
#ifdef CONFIG_ESP_WIFI_NAN_ENABLE
TABLE(nan, ESP_NETIF_INHERENT_DEFAULT_WIFI_NAN(), 0, 0, 0, "WIFI_NAN_DEF", "nan", 10)
#endif
#ifdef CONFIG_PPP_SUPPORT
TABLE(ppp, ESP_NETIF_INHERENT_DEFAULT_PPP(), 0x20, 6, 7, "PPP_DEF", "ppp", 20)
#endif
#endif
