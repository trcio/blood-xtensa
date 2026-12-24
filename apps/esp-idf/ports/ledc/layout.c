/* The C types, registers and constants ledc.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "driver/ledc.h"
#include "driver/gpio.h"
#include "hal/ledc_hal.h"
#include "soc/ledc_reg.h"
#include "soc/dport_reg.h"
#include "soc/interrupts.h"
#include "soc/io_mux_reg.h"
#include "soc/ledc_periph.h"
#include "esp_clk_tree.h"
#include "esp_heap_caps.h"
#include "esp_intr_alloc.h"
#include "esp_private/esp_sleep_internal.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

#define IS(name, value) _Static_assert((name) == (value), #name)
#define AT(type, field, offset) _Static_assert(offsetof(type, field) == (offset), #type "." #field)
IS(DR_REG_LEDC_BASE, 0x3ff59000);
AT(ledc_dev_t, channel_group[1], 0xa0); AT(ledc_dev_t, channel_group[0].channel[1], 0x14);
AT(ledc_dev_t, channel_group[0].channel[0].conf0, 0x00); AT(ledc_dev_t, channel_group[0].channel[0].hpoint, 0x04);
AT(ledc_dev_t, timer_group, 0x140); AT(ledc_dev_t, timer_group[1], 0x160); AT(ledc_dev_t, timer_group[0].timer[1], 0x148);
AT(ledc_dev_t, int_ena, 0x188); AT(ledc_dev_t, conf, 0x190);
IS(LEDC_DUTY_CHNG_END_HSCH0_INT_ENA_S, 8); IS(LEDC_DUTY_CHNG_END_LSCH0_INT_ENA_S, 16);
/* Bitfield positions have no offsetof, but the older register header names the same bits. */
IS(LEDC_TIMER_SEL_LSCH0_S, 0); IS(LEDC_TIMER_SEL_LSCH0_V, 3); IS(LEDC_SIG_OUT_EN_LSCH0_S, 2); IS(LEDC_IDLE_LV_LSCH0_S, 3); IS(LEDC_HPOINT_LSCH0_V, 0xfffff);
IS(LEDC_LSTIMER0_DUTY_RES_S, 0); IS(LEDC_LSTIMER0_DUTY_RES_V, 31); IS(LEDC_DIV_NUM_LSTIMER0_S, 5); IS(LEDC_DIV_NUM_LSTIMER0_V, 0x3ffff);
IS(LEDC_LSTIMER0_PAUSE_S, 23); IS(LEDC_LSTIMER0_RST_S, 24); IS(LEDC_TICK_SEL_LSTIMER0_S, 25); IS(LEDC_LSTIMER0_PARA_UP_S, 26);
IS(LEDC_APB_CLK_SEL_S, 0);
IS(DPORT_PERIP_CLK_EN_REG, 0x3ff000c0); IS(DPORT_PERIP_RST_EN_REG, 0x3ff000c4); IS(DPORT_LEDC_CLK_EN, 1 << 11); IS(DPORT_LEDC_RST, 1 << 11);

IS(sizeof(ledc_hal_context_t), 8);
IS(sizeof(ledc_timer_config_t), 24); AT(ledc_timer_config_t, duty_resolution, 4); AT(ledc_timer_config_t, timer_num, 8);
AT(ledc_timer_config_t, freq_hz, 12); AT(ledc_timer_config_t, clk_cfg, 16); AT(ledc_timer_config_t, deconfigure, 20);
IS(sizeof(ledc_channel_config_t), 36); AT(ledc_channel_config_t, speed_mode, 4); AT(ledc_channel_config_t, channel, 8);
AT(ledc_channel_config_t, intr_type, 12); AT(ledc_channel_config_t, timer_sel, 16); AT(ledc_channel_config_t, duty, 20);
AT(ledc_channel_config_t, hpoint, 24); AT(ledc_channel_config_t, sleep_mode, 28); AT(ledc_channel_config_t, flags, 32);
IS(sizeof(ledc_cb_param_t), 16); AT(ledc_cb_param_t, speed_mode, 4); AT(ledc_cb_param_t, channel, 8); AT(ledc_cb_param_t, duty, 12);
IS(sizeof(ledc_cbs_t), 4); IS(sizeof(ledc_signal_conn_t), 1);

IS(LEDC_HIGH_SPEED_MODE, 0); IS(LEDC_LOW_SPEED_MODE, 1); IS(LEDC_SPEED_MODE_MAX, 2); IS(LEDC_TIMER_MAX, 4); IS(LEDC_CHANNEL_MAX, 8);
IS(LEDC_AUTO_CLK, 0); IS(LEDC_USE_APB_CLK, 4); IS(LEDC_USE_RC_FAST_CLK, 8); IS(LEDC_USE_REF_TICK, 11); IS((int)LEDC_SCLK, 4);
IS(LEDC_LL_FRACTIONAL_BITS, 8); IS(LEDC_LL_DUTY_NUM_MAX, 1023); IS(LEDC_LL_DUTY_CYCLE_MAX, 1023); IS(LEDC_LL_DUTY_SCALE_MAX, 1023);
IS(LEDC_TIMER_BIT_MAX, 21); IS(SOC_LEDC_TIMER_BIT_WIDTH, 20);
IS(LEDC_DUTY_DIR_DECREASE, 0); IS(LEDC_DUTY_DIR_INCREASE, 1); IS(LEDC_DUTY_DIR_MAX, 2); IS(LEDC_FADE_WAIT_DONE, 1); IS(LEDC_FADE_MAX, 2);
IS(LEDC_INTR_FADE_END, 1); IS(LEDC_INTR_MAX, 2); IS(LEDC_FADE_END_EVT, 0); IS(LEDC_ERR_VAL, -1);
IS(LEDC_SLEEP_MODE_NO_ALIVE_NO_PD, 0); IS(LEDC_SLEEP_MODE_NO_ALIVE_ALLOW_PD, 1); IS(LEDC_SLEEP_MODE_KEEP_ALIVE, 2); IS(LEDC_SLEEP_MODE_INVALID, 3);
IS(ESP_FAIL, -1); IS(ETS_LEDC_INTR_SOURCE, 43); IS(ESP_INTR_FLAG_IRAM, 1024); IS(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT, 2052);
IS(queueQUEUE_TYPE_BINARY_SEMAPHORE, 3); IS(PIN_FUNC_GPIO, 2); IS(SOC_GPIO_VALID_OUTPUT_GPIO_MASK, 0x030EFFFFFFULL);
IS(ESP_SLEEP_DIG_USE_RC_FAST_MODE, 1); IS(ESP_CLK_TREE_SRC_FREQ_PRECISION_CACHED, 0);
_Static_assert(sizeof(_lock_t) == 4 && sizeof(portMUX_TYPE) == 8, "locks");
#if SOC_LEDC_SUPPORT_FADE_STOP || SOC_LEDC_GAMMA_CURVE_FADE_SUPPORTED || SOC_LEDC_SUPPORT_SLEEP_RETENTION || SOC_LEDC_SUPPORT_XTAL_CLOCK || !SOC_CLK_RC_FAST_SUPPORT_CALIBRATION
#error "ledc.blood leaves out what the ESP32 lacks"
#endif
#if CONFIG_PM_POWER_DOWN_PERIPHERAL_IN_LIGHT_SLEEP
#error "ledc.blood has no sleep retention module"
#endif
