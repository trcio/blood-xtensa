/* The C types, registers and constants sdm.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "driver/sdm.h"
#include "driver/gpio.h"
#include "esp_clk_tree.h"
#include "esp_heap_caps.h"
#include "esp_pm.h"
#include "hal/hal_utils.h"
#include "hal/sdm_ll.h"
#include "soc/io_mux_reg.h"
#include "soc/sdm_periph.h"

_Static_assert(sizeof(sdm_config_t) == 16 && offsetof(sdm_config_t, gpio_num) == 0 && offsetof(sdm_config_t, clk_src) == 4, "sdm_config_t");
_Static_assert(offsetof(sdm_config_t, sample_rate_hz) == 8 && offsetof(sdm_config_t, flags) == 12, "sdm_config_t");
_Static_assert(sizeof(hal_utils_clk_info_t) == 20 && offsetof(hal_utils_clk_info_t, src_freq_hz) == 0 && offsetof(hal_utils_clk_info_t, exp_freq_hz) == 4, "hal_utils_clk_info_t");
_Static_assert(offsetof(hal_utils_clk_info_t, max_integ) == 8 && offsetof(hal_utils_clk_info_t, min_integ) == 12 && offsetof(hal_utils_clk_info_t, round_opt) == 16, "hal_utils_clk_info_t");
_Static_assert(HAL_DIV_ROUND == 2 && SDM_LL_PRESCALE_MAX == 256, "divider");
_Static_assert(sizeof(sigma_delta_periph_signals.channels[0]) == 4 && offsetof(sigma_delta_signal_conn_t, channels) == 0, "signals");
_Static_assert(GPIO_SIGMADELTA0_REG == 0x3ff44f00 && GPIO_SIGMADELTA1_REG == 0x3ff44f04 && offsetof(gpio_sd_dev_t, channel[1]) == 4, "registers");
_Static_assert(GPIO_SD0_IN_S == 0 && GPIO_SD0_IN_V == 0xff && GPIO_SD0_PRESCALE_S == 8 && GPIO_SD0_PRESCALE_V == 0xff, "bits");
_Static_assert(SOC_GPIO_VALID_OUTPUT_GPIO_MASK == 0x30effffffULL && PIN_FUNC_GPIO == 2, "pads");
_Static_assert(SOC_SDM_GROUPS == 1 && SOC_SDM_CHANNELS_PER_GROUP == 8, "channels");
_Static_assert(ESP_CLK_TREE_SRC_FREQ_PRECISION_CACHED == 0 && ESP_PM_APB_FREQ_MAX == 1 && ESP_PM_NO_LIGHT_SLEEP == 2 && SDM_CLK_SRC_APB == 4, "clock and power");
_Static_assert((MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) == 0x804 && MALLOC_CAP_DEFAULT == 0x1000, "heap");
