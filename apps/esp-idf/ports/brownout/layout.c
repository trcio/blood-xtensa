/* What brownout.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "esp_private/rtc_ctrl.h"
#include "esp_system.h"
#include "hal/brownout_hal.h"
#include "soc/dport_reg.h"
#include "soc/rtc_cntl_reg.h"
#include "soc/soc_caps.h"

_Static_assert(RTC_CNTL_INT_ENA_REG == 0x3ff4803c && RTC_CNTL_INT_CLR_REG == 0x3ff48048, "registers");
_Static_assert(RTC_CNTL_BROWN_OUT_INT_ENA_M == 1 << 7 && RTC_CNTL_BROWN_OUT_INT_CLR_M == 1 << 7 && RTC_INTR_FLAG_IRAM == 1 && ESP_RST_BROWNOUT == 9, "bits");
_Static_assert(sizeof(brownout_hal_config_t) == 5 && offsetof(brownout_hal_config_t, threshold) == 0 && offsetof(brownout_hal_config_t, enabled) == 1, "a configuration");
_Static_assert(offsetof(brownout_hal_config_t, reset_enabled) == 2 && offsetof(brownout_hal_config_t, flash_power_down) == 3 && offsetof(brownout_hal_config_t, rf_power_down) == 4, "a configuration");
_Static_assert(DPORT_PERIP_CLK_EN_REG == 0x3ff000c0 && DPORT_PERIP_RST_EN_REG == 0x3ff000c4 && SOC_UART_HP_NUM == 3, "UARTs");
_Static_assert(DPORT_UART_RST == 1 << 2 && DPORT_UART1_RST == 1 << 5 && DPORT_UART2_RST == 1 << 23, "UARTs");
_Static_assert(DPORT_UART_CLK_EN == 1 << 2 && DPORT_UART1_CLK_EN == 1 << 5 && DPORT_UART2_CLK_EN == 1 << 23, "UARTs");
