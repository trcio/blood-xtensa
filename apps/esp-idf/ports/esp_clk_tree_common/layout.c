/* What esp_clk_tree_common.blood spells out, checked by the compiler that builds IDF. */
#include "esp_clk_tree.h"
#include "esp32/rom/rtc.h"
#include "hal/clk_tree_ll.h"
#include "soc/clk_tree_defs.h"
#include "soc/rtc.h"
#include "soc/rtc_cntl_reg.h"
#include "soc/soc_caps.h"

_Static_assert(ESP_CLK_TREE_SRC_FREQ_PRECISION_CACHED == 0 && ESP_CLK_TREE_SRC_FREQ_PRECISION_APPROX == 1 && ESP_CLK_TREE_SRC_FREQ_PRECISION_EXACT == 2, "precisions");
_Static_assert(SOC_CLK_RC_FAST_FREQ_APPROX == 8500000 && SOC_CLK_RC_FAST_D256_FREQ_APPROX == 33203 && SOC_CLK_XTAL32K_FREQ_APPROX == 32768, "nominal");
_Static_assert(RTC_CAL_RTC_MUX == 0 && RTC_CAL_8MD256 == 1 && RTC_CAL_32K_XTAL == 2 && RTC_CLK_CAL_FRACT == 19, "rtc_clk_cal");
_Static_assert(RTC_CNTL_CLK_CONF_REG == 0x3ff48070 && RTC_CNTL_FAST_CLK_RTC_SEL_S == 29 && RTC_CNTL_FAST_CLK_RTC_SEL_V == 1, "the fast clock");
_Static_assert(RTC_CNTL_CK8M_DIV_SEL_S == 12 && RTC_CNTL_CK8M_DIV_SEL_V == 7 && RTC_SLOW_CLK_CAL_REG == 0x3ff48050, "its divider");
_Static_assert(SOC_RTC_FAST_CLK_SRC_XTAL_D4 == 0 && SOC_RTC_FAST_CLK_SRC_RC_FAST == 1 && MHZ == 1000000, "sources");
#if !SOC_CLK_RC_FAST_D256_SUPPORTED || !SOC_CLK_XTAL32K_SUPPORTED || SOC_CLK_OSC_SLOW_SUPPORTED || !SOC_CLK_RC_FAST_SUPPORT_CALIBRATION
#error "esp_clk_tree_common.blood has the ESP32's clocks only"
#endif
