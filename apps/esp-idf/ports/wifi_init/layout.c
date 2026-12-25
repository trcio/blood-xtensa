/* What wifi_init.blood takes from C, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "esp_wifi.h"
#include "esp_pm.h"
#include "esp_private/pm_impl.h"
#include "esp_private/wifi.h"

#define IS(name, value) _Static_assert((name) == (value), #name)
#define AT(type, field, offset) _Static_assert(offsetof(type, field) == (offset), #type "." #field)
AT(wifi_init_config_t, tx_buf_type, 56); AT(wifi_init_config_t, amsdu_tx_enable, 92); AT(wifi_init_config_t, feature_caps, 120);
IS(CONFIG_FEATURE_CACHE_TX_BUF_BIT, 2); IS(sizeof(((wifi_init_config_t *)0)->amsdu_tx_enable), 4);
IS(WIFI_IF_STA, 0); IS(WIFI_IF_AP, 1); IS(ESP_PM_APB_FREQ_MAX, 1); IS(PM_MODE_LIGHT_SLEEP, 0); IS(PM_MODE_CPU_MAX, 3);
IS(ESP_ERR_WIFI_NOT_INIT, 0x3001); IS(ESP_ERR_WIFI_NOT_STOPPED, 0x3003); IS(sizeof(wifi_mac_time_update_cb_t), 4);
IS(WIFI_LOG_NONE, 0); IS(WIFI_LOG_ERROR, 1); IS(WIFI_LOG_VERBOSE, 5);
#if CONFIG_ESP_WIFI_RX_BA_WIN > CONFIG_ESP_WIFI_DYNAMIC_RX_BUFFER_NUM || CONFIG_ESP_WIFI_RX_BA_WIN > (CONFIG_ESP_WIFI_STATIC_RX_BUFFER_NUM << 1)
#error "WiFi configuration check: WIFI_RX_BA_WIN should be no larger than WIFI_DYNAMIC_RX_BUFFER_NUM and twice WIFI_STATIC_RX_BUFFER_NUM"
#endif
