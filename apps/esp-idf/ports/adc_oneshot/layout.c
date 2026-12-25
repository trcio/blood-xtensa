/* The C types and constants adc_oneshot.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "esp_adc/adc_oneshot.h"
#include "esp_clk_tree.h"
#include "esp_heap_caps.h"
#include "esp_private/esp_sleep_internal.h"
#include "hal/adc_ll.h"
#include "hal/adc_oneshot_hal.h"
#include "hal/rtc_io_types.h"
#include "soc/adc_periph.h"

_Static_assert(sizeof(adc_oneshot_hal_ctx_t) == 100, "adc_oneshot_hal_ctx_t");
_Static_assert(sizeof(adc_oneshot_unit_init_cfg_t) == 12 && offsetof(adc_oneshot_unit_init_cfg_t, unit_id) == 0 && offsetof(adc_oneshot_unit_init_cfg_t, clk_src) == 4 && offsetof(adc_oneshot_unit_init_cfg_t, ulp_mode) == 8, "adc_oneshot_unit_init_cfg_t");
_Static_assert(sizeof(adc_oneshot_chan_cfg_t) == 8 && offsetof(adc_oneshot_chan_cfg_t, atten) == 0 && offsetof(adc_oneshot_chan_cfg_t, bitwidth) == 4, "adc_oneshot_chan_cfg_t");
_Static_assert(sizeof(adc_oneshot_hal_chan_cfg_t) == 8 && offsetof(adc_oneshot_hal_chan_cfg_t, atten) == 0 && offsetof(adc_oneshot_hal_chan_cfg_t, bitwidth) == 4, "adc_oneshot_hal_chan_cfg_t");
_Static_assert(sizeof(adc_oneshot_hal_cfg_t) == 16 && offsetof(adc_oneshot_hal_cfg_t, unit) == 0 && offsetof(adc_oneshot_hal_cfg_t, work_mode) == 4, "adc_oneshot_hal_cfg_t");
_Static_assert(offsetof(adc_oneshot_hal_cfg_t, clk_src) == 8 && offsetof(adc_oneshot_hal_cfg_t, clk_src_freq_hz) == 12, "adc_oneshot_hal_cfg_t");
_Static_assert(ADC_ULP_MODE_DISABLE == 0 && ADC_ULP_MODE_FSM == 1 && ADC_HAL_SINGLE_READ_MODE == 0 && ADC_HAL_LP_MODE == 3, "modes");
_Static_assert(ADC_DIGI_CLK_SRC_DEFAULT == 6 && ESP_CLK_TREE_SRC_FREQ_PRECISION_CACHED == 0, "clock");
_Static_assert(RTC_GPIO_MODE_DISABLED == 3 && ESP_SLEEP_USE_ADC_TSEN_MONITOR_MODE == 2 && ESP_ERR_TIMEOUT == 0x107, "pads, sleep and errors");
_Static_assert(SOC_ADC_PERIPH_NUM == 2 && SOC_ADC_CHANNEL_NUM(0) == 8 && SOC_ADC_CHANNEL_NUM(1) == 10 && sizeof(adc_channel_io_map[0]) == 40, "channels");
_Static_assert(SOC_ADC_ATTEN_NUM == 4 && SOC_ADC_RTC_MIN_BITWIDTH == 9 && SOC_ADC_RTC_MAX_BITWIDTH == 12 && ADC_BITWIDTH_DEFAULT == 0, "settings");
_Static_assert((MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) == 0x804 && MALLOC_CAP_DEFAULT == 0x1000, "heap");
#if !SOC_ADC_RTC_CTRL_SUPPORTED || SOC_LP_ADC_SUPPORTED || SOC_ADC_CALIBRATION_V1_SUPPORTED || ADC_LL_POWER_MANAGE_SUPPORTED || !ADC_LL_RTC_GPIO_SUPPORTED || !SOC_LIGHT_SLEEP_SUPPORTED
#error "adc_oneshot.blood reads through the RTC controller, and leaves out the hardware calibration, power switch and low-power core the ESP32 lacks"
#endif
