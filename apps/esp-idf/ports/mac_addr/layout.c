/* What mac_addr.blood spells out, checked by the compiler that builds IDF. */
#include "esp_mac.h"
#include "esp_err.h"
#include "esp_efuse_table.h"
#include "soc/soc_caps.h"

_Static_assert(ESP_MAC_WIFI_STA == 0 && ESP_MAC_WIFI_SOFTAP == 1 && ESP_MAC_BT == 2 && ESP_MAC_ETH == 3, "interfaces");
_Static_assert(ESP_MAC_BASE == 5 && ESP_MAC_EFUSE_FACTORY == 6 && ESP_MAC_EFUSE_CUSTOM == 7, "where the base comes from");
_Static_assert(ESP_ERR_INVALID_CRC == 0x109 && ESP_ERR_INVALID_VERSION == 0x10a && ESP_FAIL == -1, "errors");
#if !CONFIG_ESP_MAC_ADDR_UNIVERSE_BT || !SOC_WIFI_SUPPORTED || defined(SOC_IEEE802154_SUPPORTED)
#error "mac_addr.blood has the ESP32's table"
#endif
/* The fields by the names the Blood links them with. */
#define SAME(a, b) _Static_assert(__builtin_strcmp(#a, #b) == 0, #a)
#define NAME(a, b) SAME(a, b)
NAME(ESP_EFUSE_MAC_FACTORY, ESP_EFUSE_MAC);
NAME(ESP_EFUSE_MAC_FACTORY_CRC, ESP_EFUSE_MAC_CRC);
NAME(ESP_EFUSE_MAC_CUSTOM_CRC, ESP_EFUSE_CUSTOM_MAC_CRC);
NAME(ESP_EFUSE_MAC_CUSTOM_VER, ESP_EFUSE_MAC_VERSION);
