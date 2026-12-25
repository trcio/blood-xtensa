/* What rtc_time.blood spells out, checked by the compiler that builds IDF. */
#include "esp32/rom/rtc.h"
#include "hal/clk_tree_ll.h"
#include "soc/clk_tree_defs.h"
#include "soc/dport_reg.h"
#include "soc/periph_defs.h"
#include "soc/rtc.h"
#include "soc/rtc_cntl_reg.h"
#include "soc/timer_group_reg.h"

_Static_assert(RTC_CNTL_CLK_CONF_REG == 0x3ff48070 && RTC_CNTL_ENB_CK8M == 1 << 6 && RTC_CNTL_ENB_CK8M_DIV == 1 << 7, "the clocks' register");
_Static_assert(RTC_CNTL_DIG_XTAL32K_EN_M == 1 << 8 && RTC_CNTL_DIG_CLK8M_D256_EN_M == 1 << 9, "the clocks' register");
_Static_assert(TIMG_RTCCALICFG_REG(0) == 0x3ff5f068 && TIMG_RTCCALICFG1_REG(0) == 0x3ff5f06c, "the measurement's registers");
_Static_assert(TIMG_RTC_CALI_START_CYCLING == 1 << 12 && TIMG_RTC_CALI_CLK_SEL_S == 13 && TIMG_RTC_CALI_CLK_SEL_V == 3 && TIMG_RTC_CALI_RDY == 1 << 15, "their bits");
_Static_assert(TIMG_RTC_CALI_MAX_S == 16 && TIMG_RTC_CALI_MAX_V == 0x7fff && (unsigned)TIMG_RTC_CALI_START == 1u << 31, "their bits");
_Static_assert(TIMG_RTC_CALI_VALUE == 0x1ffffff && TIMG_RTC_CALI_VALUE_S == 7, "the result");
_Static_assert(RTC_CAL_RTC_MUX == 0 && RTC_CAL_8MD256 == 1 && RTC_CAL_32K_XTAL == 2 && RTC_CLK_CAL_FRACT == 19 && MHZ == 1000000, "rtc_cal_sel_t");
_Static_assert(SOC_RTC_SLOW_CLK_SRC_XTAL32K == 1 && SOC_RTC_SLOW_CLK_SRC_RC_FAST_D256 == 2 && SOC_XTAL_FREQ_AUTO == 0 && SOC_XTAL_FREQ_40M == 40, "sources");
_Static_assert(SOC_CLK_RC_SLOW_FREQ_APPROX == 150000 && SOC_CLK_RC_FAST_D256_FREQ_APPROX == 33203 && SOC_CLK_XTAL32K_FREQ_APPROX == 32768, "frequencies");
_Static_assert(RTC_CNTL_TIME_UPDATE_REG == 0x3ff4800c && RTC_CNTL_TIME0_REG == 0x3ff48010 && RTC_CNTL_TIME1_REG == 0x3ff48014, "the time's registers");
_Static_assert((unsigned)RTC_CNTL_TIME_UPDATE == 1u << 31 && RTC_CNTL_TIME_VALID == 1 << 30 && RTC_CNTL_TIME_VALID_INT_CLR == 1 << 4 && RTC_CNTL_INT_CLR_REG == 0x3ff48048, "their bits");
_Static_assert(PERIPH_TIMG0_MODULE == 8 && DPORT_TIMERGROUP_CLK_EN == 1 << 13 && DPORT_TIMERGROUP_RST == 1 << 13, "timer group 0");
_Static_assert(DPORT_PERIP_CLK_EN_REG == 0x3ff000c0 && DPORT_PERIP_RST_EN_REG == 0x3ff000c4, "clocks and resets");
_Static_assert(TIMG_WDTCONFIG0_REG(0) == 0x3ff5f048 && TIMG_WDT_FLASHBOOT_MOD_EN == 1 << 14, "wdtconfig0");
