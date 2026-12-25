/* What clk.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "hal/wdt_hal.h"
#include "soc/dport_reg.h"
#include "soc/i2s_reg.h"
#include "soc/periph_defs.h"
#include "soc/reset_reasons.h"
#include "soc/rtc.h"
#include "soc/rtc_cntl_reg.h"

_Static_assert(SOC_RTC_SLOW_CLK_SRC_RC_SLOW == 0 && SOC_RTC_SLOW_CLK_SRC_XTAL32K == 1 && SOC_RTC_SLOW_CLK_SRC_RC_FAST_D256 == 2, "slow clocks");
_Static_assert(RTC_CNTL_ANA_CLK_RTC_SEL_V == 3 && SOC_RTC_FAST_CLK_SRC_RC_FAST == 1 && SOC_XTAL_FREQ_AUTO == 0, "clocks");
_Static_assert(RTC_CAL_RTC_MUX == 0 && RTC_CAL_32K_XTAL == 2 && RTC_CLK_CAL_FRACT == 19, "measurements");
_Static_assert(RTC_CNTL_CK8M_WAIT_DEFAULT == 20 && RTC_CNTL_XTL_BUF_WAIT_DEFAULT == 20 && RTC_CNTL_PLL_BUF_WAIT_DEFAULT == 20 && sizeof(rtc_config_t) == 4, "RTC_CONFIG_DEFAULT");
_Static_assert(sizeof(rtc_cpu_freq_config_t) == 16 && offsetof(rtc_cpu_freq_config_t, source) == 0 && offsetof(rtc_cpu_freq_config_t, source_freq_mhz) == 4, "rtc_cpu_freq_config_t");
_Static_assert(offsetof(rtc_cpu_freq_config_t, div) == 8 && offsetof(rtc_cpu_freq_config_t, freq_mhz) == 12, "rtc_cpu_freq_config_t");
_Static_assert(sizeof(wdt_hal_context_t) == 8 && WDT_RWDT == 0 && WDT_STAGE0 == 0 && WDT_STAGE_ACTION_RESET_RTC == 4 && DR_REG_RTCCNTL_BASE == 0x3ff48000, "the watchdog");
_Static_assert(DPORT_PERIP_CLK_EN_REG == 0x3ff000c0 && DPORT_PERIP_RST_EN_REG == 0x3ff000c4 && DPORT_WIFI_CLK_EN_REG == 0x3ff000cc, "registers");
_Static_assert(DPORT_PERI_CLK_EN_REG == 0x3ff0001c && DPORT_PERI_RST_EN_REG == 0x3ff00020, "registers");
_Static_assert(I2S_CLKM_CONF_REG(0) == 0x3ff4f0ac && I2S_CLKM_CONF_REG(1) == 0x3ff6d0ac && I2S_CLKA_ENA == 1 << 21, "I2S");
_Static_assert((DPORT_WDG_CLK_EN | DPORT_PCNT_CLK_EN | DPORT_LEDC_CLK_EN | DPORT_TIMERGROUP1_CLK_EN | DPORT_PWM0_CLK_EN | DPORT_TWAI_CLK_EN | DPORT_PWM1_CLK_EN
                | DPORT_PWM2_CLK_EN | DPORT_PWM3_CLK_EN) == 0x61a8c08, "left on");
_Static_assert((DPORT_PERI_EN_AES | DPORT_PERI_EN_SHA | DPORT_PERI_EN_RSA | DPORT_PERI_EN_SECUREBOOT) == 0xf, "cryptography left on");
_Static_assert((DPORT_WIFI_CLK_WIFI_EN | DPORT_WIFI_CLK_BT_EN_M | DPORT_WIFI_CLK_UNUSED_BIT5 | DPORT_WIFI_CLK_UNUSED_BIT12 | DPORT_WIFI_CLK_SDIOSLAVE_EN
                | DPORT_WIFI_CLK_SDIO_HOST_EN | DPORT_WIFI_CLK_EMAC_EN) == 0x37c36, "radio left on");
_Static_assert((DPORT_I2S0_CLK_EN | DPORT_SPI2_CLK_EN | DPORT_I2C_EXT0_CLK_EN | DPORT_UHCI0_CLK_EN | DPORT_RMT_CLK_EN | DPORT_UHCI1_CLK_EN | DPORT_SPI3_CLK_EN
                | DPORT_I2C_EXT1_CLK_EN | DPORT_I2S1_CLK_EN | DPORT_SPI_DMA_CLK_EN) == 0x6513d0, "fresh");
_Static_assert(DPORT_UART_CLK_EN == 1 << 2 && DPORT_UART1_CLK_EN == 1 << 5 && DPORT_UART2_CLK_EN == 1 << 23, "UARTs");
_Static_assert(DPORT_SPI01_CLK_EN == 1 << 1 && DPORT_SPI2_CLK_EN == 1 << 6 && DPORT_SPI3_CLK_EN == 1 << 16 && PERIPH_RNG_MODULE == 24, "the rest");
_Static_assert(RESET_REASON_CPU0_MWDT0 == 11 && RESET_REASON_CPU0_SW == 12 && RESET_REASON_CPU0_RTC_WDT == 13, "a reset of core 0");
_Static_assert(RESET_REASON_CPU1_MWDT1 == 11 && RESET_REASON_CPU1_SW == 12 && RESET_REASON_CPU1_RTC_WDT == 13, "a reset of core 1");
