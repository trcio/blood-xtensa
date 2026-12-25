/* What phy_common.blood takes from C, checked by the compiler that builds IDF. */
#include <stddef.h>
#include <sys/lock.h>
#include "driver/gpio.h"
#include "esp_phy.h"
#include "esp_phy_init.h"
#include "esp_timer.h"
#include "soc/gpio_sig_map.h"

#define IS(name, value) _Static_assert((name) == (value), #name)
#define AT(type, field, offset) _Static_assert(offsetof(type, field) == (offset), #type "." #field)
IS(PHY_MODEM_WIFI, 1); IS(PHY_MODEM_BT, 2); IS(PHY_MODEM_IEEE802154, 4); IS(sizeof(_lock_t), 4);
AT(esp_phy_ant_config_t, rx_ant_mode, 0); AT(esp_phy_ant_config_t, rx_ant_default, 4); AT(esp_phy_ant_config_t, tx_ant_mode, 8);
IS(sizeof(esp_phy_ant_config_t), 16); IS(sizeof(esp_phy_ant_gpio_config_t), 4);
IS(ESP_PHY_ANT_MODE_ANT1, 1); IS(ESP_PHY_ANT_MODE_AUTO, 2); IS(ESP_PHY_ANT_MODE_MAX, 3); IS(ESP_PHY_ANT_MAX, 2);
AT(gpio_config_t, pin_bit_mask, 0); AT(gpio_config_t, mode, 8); AT(gpio_config_t, pull_up_en, 12); AT(gpio_config_t, pull_down_en, 16);
AT(gpio_config_t, intr_type, 20); IS(sizeof(gpio_config_t), 24); IS(GPIO_MODE_OUTPUT, 2); IS(GPIO_INTR_DISABLE, 0);
IS(ANT_SEL0_IDX, 216);
AT(esp_timer_create_args_t, callback, 0); AT(esp_timer_create_args_t, arg, 4); AT(esp_timer_create_args_t, dispatch_method, 8);
AT(esp_timer_create_args_t, name, 12); IS(sizeof(esp_timer_create_args_t), 20); IS(ESP_TIMER_TASK, 0);
