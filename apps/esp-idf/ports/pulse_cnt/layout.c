/* The C types, registers and constants pulse_cnt.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "driver/pulse_cnt.h"
#include "esp_heap_caps.h"
#include "esp_intr_alloc.h"
#include "esp_pm.h"
#include "hal/gpio_ll.h"
#include "hal/pcnt_ll.h"
#include "soc/gpio_pins.h"
#include "soc/gpio_reg.h"
#include "soc/pcnt_periph.h"
#include "soc/pcnt_reg.h"

_Static_assert(sizeof(pcnt_unit_config_t) == 16 && offsetof(pcnt_unit_config_t, low_limit) == 0 && offsetof(pcnt_unit_config_t, high_limit) == 4, "pcnt_unit_config_t");
_Static_assert(offsetof(pcnt_unit_config_t, intr_priority) == 8 && offsetof(pcnt_unit_config_t, flags) == 12, "pcnt_unit_config_t");
_Static_assert(sizeof(pcnt_chan_config_t) == 12 && offsetof(pcnt_chan_config_t, edge_gpio_num) == 0 && offsetof(pcnt_chan_config_t, level_gpio_num) == 4 && offsetof(pcnt_chan_config_t, flags) == 8, "pcnt_chan_config_t");
_Static_assert(sizeof(pcnt_glitch_filter_config_t) == 4 && sizeof(pcnt_event_callbacks_t) == 4 && offsetof(pcnt_event_callbacks_t, on_reach) == 0, "small structs");
_Static_assert(sizeof(pcnt_watch_event_data_t) == 8 && offsetof(pcnt_watch_event_data_t, watch_point_value) == 0 && offsetof(pcnt_watch_event_data_t, zero_cross_mode) == 4, "pcnt_watch_event_data_t");
_Static_assert(PCNT_UNIT_ZERO_CROSS_INVALID == 4, "zero cross modes");

_Static_assert(offsetof(pcnt_signal_conn_t, groups[0].units[1]) == 20 && offsetof(pcnt_signal_conn_t, groups[0].units[0].channels[1]) == 8, "signals");
_Static_assert(offsetof(pcnt_signal_conn_t, groups[0].units[0].channels[0].pulse_sig) == 0 && offsetof(pcnt_signal_conn_t, groups[0].units[0].channels[0].control_sig) == 4, "signals");
_Static_assert(offsetof(pcnt_signal_conn_t, groups[0].irq) == 160, "signals");

_Static_assert(PCNT_LL_WATCH_EVENT_THRES1 == 0 && PCNT_LL_WATCH_EVENT_THRES0 == 1 && PCNT_LL_WATCH_EVENT_LOW_LIMIT == 2, "events");
_Static_assert(PCNT_LL_WATCH_EVENT_HIGH_LIMIT == 3 && PCNT_LL_WATCH_EVENT_ZERO_CROSS == 4 && PCNT_LL_WATCH_EVENT_MAX == 5, "events");
_Static_assert(PCNT_LL_MAX_GLITCH_WIDTH == 1023 && PCNT_LL_MAX_LIM == 32767 && PCNT_LL_MIN_LIN == -32768, "limits");
_Static_assert(SOC_PCNT_GROUPS == 1 && SOC_PCNT_UNITS_PER_GROUP == 8 && SOC_PCNT_CHANNELS_PER_UNIT == 2 && SOC_PCNT_THRES_POINT_PER_UNIT == 2, "units");

_Static_assert(PCNT_U0_CONF0_REG == 0x3ff57000 && PCNT_U0_CONF1_REG == 0x3ff57004 && PCNT_U0_CONF2_REG == 0x3ff57008 && PCNT_U1_CONF0_REG == 0x3ff5700c, "config registers");
_Static_assert(PCNT_U0_CNT_REG == 0x3ff57060 && PCNT_U1_CNT_REG == 0x3ff57064 && PCNT_U0_STATUS_REG == 0x3ff57090 && PCNT_U1_STATUS_REG == 0x3ff57094, "unit registers");
_Static_assert(PCNT_INT_ST_REG == 0x3ff57084 && PCNT_INT_ENA_REG == 0x3ff57088 && PCNT_INT_CLR_REG == 0x3ff5708c && PCNT_CTRL_REG == 0x3ff570b0, "shared registers");
_Static_assert(PCNT_FILTER_THRES_U0_S == 0 && PCNT_FILTER_THRES_U0_V == 1023 && PCNT_FILTER_EN_U0_S == 10, "filter");
_Static_assert(PCNT_THR_THRES1_EN_U0_S == 15 && PCNT_THR_THRES0_EN_U0_S == 14 && PCNT_THR_L_LIM_EN_U0_S == 13 && PCNT_THR_H_LIM_EN_U0_S == 12 && PCNT_THR_ZERO_EN_U0_S == 11, "event switches");
_Static_assert(PCNT_CH0_NEG_MODE_U0_S == 16 && PCNT_CH0_POS_MODE_U0_S == 18 && PCNT_CH0_HCTRL_MODE_U0_S == 20 && PCNT_CH0_LCTRL_MODE_U0_S == 22, "channel 0");
_Static_assert(PCNT_CH1_NEG_MODE_U0_S == 24 && PCNT_CH1_POS_MODE_U0_S == 26 && PCNT_CH1_HCTRL_MODE_U0_S == 28 && PCNT_CH1_LCTRL_MODE_U0_S == 30, "channel 1");
_Static_assert(PCNT_CNT_H_LIM_U0_S == 0 && PCNT_CNT_L_LIM_U0_S == 16 && PCNT_CNT_THRES0_U0_S == 0 && PCNT_CNT_THRES1_U0_S == 16, "limits and thresholds");
_Static_assert(PCNT_CNT_PAUSE_U0_S == 1 && PCNT_CNT_PAUSE_U1_S == 3, "control");
_Static_assert(GPIO_ENABLE_W1TS_REG == 0x3ff44024 && GPIO_ENABLE1_W1TS_REG == 0x3ff44030, "pads");
_Static_assert(GPIO_MATRIX_CONST_ONE_INPUT == 0x38 && GPIO_MATRIX_CONST_ZERO_INPUT == 0x30 && PIN_FUNC_GPIO == 2, "matrix");
_Static_assert(DPORT_PERIP_CLK_EN_REG == 0x3ff000c0 && DPORT_PERIP_RST_EN_REG == 0x3ff000c4 && DPORT_PCNT_CLK_EN == 1024 && DPORT_PCNT_RST == 1024, "clock");
_Static_assert(ESP_INTR_FLAG_INTRDISABLED == 2048 && ESP_INTR_FLAG_SHARED == 256 && ESP_INTR_FLAG_IRAM == 1024 && ESP_INTR_FLAG_LOWMED == 14, "interrupt flags");
_Static_assert((MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) == 0x804 && MALLOC_CAP_DEFAULT == 0x1000 && ESP_PM_APB_FREQ_MAX == 1, "heap and power");
#if SOC_PCNT_SUPPORT_STEP_NOTIFY || SOC_PCNT_SUPPORT_CLEAR_SIGNAL || SOC_PCNT_SUPPORT_SLEEP_RETENTION || SOC_RCC_IS_INDEPENDENT || PCNT_LL_STEP_NOTIFY_DIR_LIMIT
#error "pulse_cnt.blood leaves out what the ESP32 lacks: watch steps, the clear signal, register backup for light sleep, a clock switch of its own"
#endif
