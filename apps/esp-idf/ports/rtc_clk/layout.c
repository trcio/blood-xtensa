/* What rtc_clk.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "esp32/rom/rtc.h"
#include "esp_private/esp_sleep_internal.h"
#include "esp_private/systimer.h"
#include "hal/clk_tree_ll.h"
#include "soc/dport_reg.h"
#include "soc/efuse_reg.h"
#include "soc/gpio_reg.h"
#include "soc/regi2c_apll.h"
#include "soc/regi2c_bbpll.h"
#include "soc/rtc.h"
#include "soc/rtc_cntl_reg.h"
#include "soc/rtc_io_reg.h"
#include "soc/sens_reg.h"
#include "soc/syscon_reg.h"
#include "soc/timer_group_reg.h"

#define U(x) ((unsigned)(x))
_Static_assert(RTC_CNTL_OPTIONS0_REG == 0x3ff48000 && RTC_CNTL_TIMER1_REG == 0x3ff4801c && RTC_CNTL_ANA_CONF_REG == 0x3ff48030, "registers");
_Static_assert(RTC_CNTL_CLK_CONF_REG == 0x3ff48070 && RTC_CNTL_REG == 0x3ff4807c && RTC_XTAL_FREQ_REG == 0x3ff480b0 && RTC_APB_FREQ_REG == 0x3ff480b4, "registers");
_Static_assert((RTC_CNTL_BB_I2C_FORCE_PD | RTC_CNTL_BBPLL_FORCE_PD | RTC_CNTL_BBPLL_I2C_FORCE_PD) == 0x540 && RTC_CNTL_BIAS_I2C_FORCE_PD == 1 << 18, "options");
_Static_assert(RTC_CNTL_CK8M_WAIT_S == 6 && RTC_CNTL_CK8M_WAIT_V == 0xff && CLK_LL_RC_FAST_ENABLE_WAIT_DEFAULT == 5 && CLK_LL_RC_FAST_WAIT_DEFAULT == 20, "waits");
_Static_assert(RTC_CNTL_PLLA_FORCE_PU == 1 << 24 && RTC_CNTL_PLLA_FORCE_PD == 1 << 23, "the audio PLL");
_Static_assert(RTC_CNTL_ENB_CK8M == 1 << 6 && RTC_CNTL_ENB_CK8M_DIV == 1 << 7 && RTC_CNTL_DIG_XTAL32K_EN_M == 1 << 8 && RTC_CNTL_DIG_CLK8M_EN_M == 1 << 10, "clocks");
_Static_assert(RTC_CNTL_SOC_CLK_SEL_S == 27 && RTC_CNTL_SOC_CLK_SEL_V == 3 && RTC_CNTL_FAST_CLK_RTC_SEL_S == 29 && RTC_CNTL_FAST_CLK_RTC_SEL_V == 1, "sources");
_Static_assert(RTC_CNTL_ANA_CLK_RTC_SEL_S == 30 && RTC_CNTL_ANA_CLK_RTC_SEL_V == 3, "sources");
_Static_assert(RTC_CNTL_DIG_DBIAS_WAK_S == 11 && RTC_CNTL_DIG_DBIAS_WAK_V == 7 && DIG_DBIAS_2M == 2 && DIG_DBIAS_XTAL == 4 && DIG_DBIAS_240M == 7, "voltages");
#if CONFIG_ESPTOOLPY_FLASHFREQ_80M
_Static_assert(DIG_DBIAS_80M_160M == 7, "voltages");
#else
_Static_assert(DIG_DBIAS_80M_160M == 4, "voltages");
#endif
_Static_assert(RTC_DISABLE_ROM_LOG == 0x10001, "the quiet ROM");
_Static_assert(RTC_IO_XTAL_32K_PAD_REG == 0x3ff4848c && (RTC_IO_X32N_MUX_SEL | RTC_IO_X32P_MUX_SEL) == 3 << 17 && RTC_IO_XPD_XTAL_32K_M == 1 << 19, "the 32 kHz pads");
_Static_assert((RTC_IO_X32P_RDE | RTC_IO_X32P_RUE | RTC_IO_X32N_RUE | RTC_IO_X32N_RDE | RTC_IO_X32N_FUN_IE | RTC_IO_X32P_FUN_IE) == 0x18c00820, "their pulls and inputs");
_Static_assert((RTC_IO_X32P_RUE | RTC_IO_X32N_RDE) == (1 << 22 | 1 << 28), "their pulls at a start");
_Static_assert(RTC_IO_DAC_XTAL_32K_S == 20 && RTC_IO_DAC_XTAL_32K_V == 3 && RTC_IO_DRES_XTAL_32K_S == 3 && RTC_IO_DRES_XTAL_32K_V == 3, "their oscillator");
_Static_assert(RTC_IO_DBIAS_XTAL_32K_S == 1 && RTC_IO_DBIAS_XTAL_32K_V == 3, "their oscillator");
_Static_assert(CLK_LL_XTAL_32K_DAC_VAL == 1 && CLK_LL_XTAL_32K_DRES_VAL == 3 && CLK_LL_XTAL_32K_DBIAS_VAL == 0, "a crystal");
_Static_assert(CLK_LL_XTAL_32K_EXT_DAC_VAL == 2 && CLK_LL_XTAL_32K_EXT_DRES_VAL == 3 && CLK_LL_XTAL_32K_EXT_DBIAS_VAL == 1, "a clock on the pin");
_Static_assert(CLK_LL_XTAL_32K_BOOTSTRAP_DAC_VAL == 3 && CLK_LL_XTAL_32K_BOOTSTRAP_DRES_VAL == 3 && CLK_LL_XTAL_32K_BOOTSTRAP_DBIAS_VAL == 0, "a start with pulses");
_Static_assert(RTC_IO_TOUCH_CFG_REG == 0x3ff48490 && U(RTC_IO_TOUCH_XPD_BIAS_M) == 1u << 31 && RTC_IO_TOUCH_DCUR == 3 && RTC_IO_TOUCH_DCUR_S == 23, "the touch sensor");
_Static_assert(RTC_IO_TOUCH_PAD8_REG == 0x3ff484b4 && RTC_IO_TOUCH_PAD8_DAC == 7 && RTC_IO_TOUCH_PAD8_DAC_S == 23 && RTC_IO_TOUCH_PAD9_REG == 0x3ff484b8, "its pads");
_Static_assert(RTC_IO_TOUCH_PAD9_XPD_M == 1 << 20 && RTC_IO_TOUCH_PAD9_TIE_OPT_M == 1 << 21 && RTC_IO_TOUCH_PAD9_START_M == 1 << 22, "its pads");
_Static_assert(SENS_SAR_TOUCH_CTRL2_REG == 0x3ff48884 && SENS_TOUCH_START_FSM_EN_M == 1 << 11, "its timer");
_Static_assert(XTAL32K_P_GPIO_NUM == 32 && XTAL32K_N_GPIO_NUM == 33 && GPIO_OUT1_W1TS_REG == 0x3ff44014 && GPIO_OUT1_W1TC_REG == 0x3ff44018, "GPIO");
_Static_assert(GPIO_ENABLE1_W1TS_REG == 0x3ff44030 && GPIO_ENABLE1_W1TC_REG == 0x3ff44034 && 1000000 / SOC_CLK_XTAL32K_FREQ_APPROX / 2 == 15, "GPIO");
_Static_assert(SYSCON_SYSCLK_CONF_REG == 0x3ff66000 && SYSCON_PRE_DIV_CNT_S == 0 && SYSCON_PRE_DIV_CNT_V == 0x3ff && SYSCON_XTAL_TICK_CONF_REG == 0x3ff66004, "dividers");
_Static_assert(SYSCON_PLL_TICK_CONF_REG == 0x3ff66008 && SYSCON_CK8M_TICK_CONF_REG == 0x3ff6600c && DPORT_CPU_PER_CONF_REG == 0x3ff0003c, "dividers");
_Static_assert(DPORT_CPUPERIOD_SEL_S == 0 && DPORT_CPUPERIOD_SEL_V == 3, "the PLL's frequency for the CPU");
_Static_assert(LACT_MODULE == 0 && LACT_TICKS_PER_US == 2 && TIMG_LACTCONFIG_REG(0) == 0x3ff5f070 && TIMG_LACT_DIVIDER_S == 13 && TIMG_LACT_DIVIDER_V == 0xffff, "esp_timer's counter");
_Static_assert(EFUSE_BLK0_RDATA3_REG == 0x3ff5a00c && EFUSE_RD_CHIP_VER_REV1_S == 15 && ESP_SLEEP_RTC_USE_RC_FAST_MODE == 0, "the rest");
_Static_assert(SOC_CPU_CLK_SRC_XTAL == 0 && SOC_CPU_CLK_SRC_PLL == 1 && SOC_CPU_CLK_SRC_RC_FAST == 2 && SOC_CPU_CLK_SRC_APLL == 3, "the CPU's sources");
_Static_assert(SOC_RTC_SLOW_CLK_SRC_RC_SLOW == 0 && SOC_RTC_SLOW_CLK_SRC_XTAL32K == 1 && SOC_RTC_SLOW_CLK_SRC_RC_FAST_D256 == 2, "the RTC's sources");
_Static_assert(SOC_CLK_RC_SLOW_FREQ_APPROX == 150000 && SOC_CLK_XTAL32K_FREQ_APPROX == 32768 && SOC_CLK_RC_FAST_D256_FREQ_APPROX == 33203 && SOC_CLK_RC_FAST_FREQ_APPROX == 8500000, "frequencies");
_Static_assert(SOC_DELAY_PLL_DBIAS_RAISE == 3 && SOC_DELAY_PLL_ENABLE_WITH_150K == 80 && SOC_DELAY_PLL_ENABLE_WITH_32K == 160 && SOC_DELAY_RTC_FAST_CLK_SWITCH == 3, "delays");
_Static_assert(SOC_DELAY_RTC_SLOW_CLK_SWITCH == 300 && SOC_DELAY_RC_FAST_ENABLE == 50 && SOC_DELAY_RC_FAST_DIGI_SWITCH == 5, "delays");
_Static_assert(CLK_LL_APLL_MULTIPLIER_MIN_HZ == 350000000 && CLK_LL_APLL_MULTIPLIER_MAX_HZ == 500000000, "the audio PLL's limits");
_Static_assert(I2C_BBPLL == 0x66 && I2C_BBPLL_HOSTID == 4 && I2C_BBPLL_IR_CAL_DELAY == 0 && I2C_BBPLL_IR_CAL_EXT_CAP == 1 && I2C_BBPLL_OC_ENB_FCAL == 4, "the PLL");
_Static_assert(I2C_BBPLL_OC_ENB_VCON == 10 && I2C_BBPLL_BBADC_CAL_7_0 == 12 && I2C_BBPLL_ENDIV5 == 11 && I2C_BBPLL_BBADC_DSMP == 9, "the PLL");
_Static_assert(I2C_BBPLL_OC_LREF == 2 && I2C_BBPLL_OC_DIV_7_0 == 3 && I2C_BBPLL_OC_DCUR == 5, "the PLL");
_Static_assert(CLK_LL_BBPLL_IR_CAL_DELAY_VAL == 0x18 && CLK_LL_BBPLL_IR_CAL_EXT_CAP_VAL == 0x20 && CLK_LL_BBPLL_OC_ENB_FCAL_VAL == 0x9a, "its values");
_Static_assert(CLK_LL_BBPLL_OC_ENB_VCON_VAL == 0 && CLK_LL_BBPLL_BBADC_CAL_7_0_VAL == 0 && CLK_LL_BBPLL_ENDIV5_VAL_320M == 0x43 && CLK_LL_BBPLL_BBADC_DSMP_VAL_320M == 0x84, "its values");
_Static_assert(CLK_LL_BBPLL_ENDIV5_VAL_480M == 0xc3 && CLK_LL_BBPLL_BBADC_DSMP_VAL_480M == 0x74, "its values");
_Static_assert(I2C_APLL == 0x6d && I2C_APLL_HOSTID == 3 && I2C_APLL_DSDM2 == 7 && I2C_APLL_DSDM2_MSB == 5 && I2C_APLL_DSDM2_LSB == 0, "the audio PLL");
_Static_assert(I2C_APLL_DSDM0 == 9 && I2C_APLL_DSDM0_MSB == 7 && I2C_APLL_DSDM0_LSB == 0 && I2C_APLL_DSDM1 == 8 && I2C_APLL_DSDM1_MSB == 7 && I2C_APLL_DSDM1_LSB == 0, "the audio PLL");
_Static_assert(I2C_APLL_SDM_STOP == 5 && I2C_APLL_OR_OUTPUT_DIV == 4 && I2C_APLL_OR_OUTPUT_DIV_MSB == 4 && I2C_APLL_OR_OUTPUT_DIV_LSB == 0, "the audio PLL");
_Static_assert(I2C_APLL_IR_CAL_DELAY == 0 && I2C_APLL_OR_CAL_END == 3 && I2C_APLL_OR_CAL_END_MSB == 7 && I2C_APLL_OR_CAL_END_LSB == 7, "the audio PLL");
_Static_assert(CLK_LL_APLL_SDM_STOP_VAL_1 == 0x09 && CLK_LL_APLL_SDM_STOP_VAL_2_REV0 == 0x69 && CLK_LL_APLL_SDM_STOP_VAL_2_REV1 == 0x49, "its values");
_Static_assert(CLK_LL_APLL_CAL_DELAY_1 == 0x0f && CLK_LL_APLL_CAL_DELAY_2 == 0x3f && CLK_LL_APLL_CAL_DELAY_3 == 0x1f, "its values");
_Static_assert(sizeof(rtc_cpu_freq_config_t) == 16 && offsetof(rtc_cpu_freq_config_t, source) == 0 && offsetof(rtc_cpu_freq_config_t, source_freq_mhz) == 4, "rtc_cpu_freq_config_t");
_Static_assert(offsetof(rtc_cpu_freq_config_t, div) == 8 && offsetof(rtc_cpu_freq_config_t, freq_mhz) == 12, "rtc_cpu_freq_config_t");
