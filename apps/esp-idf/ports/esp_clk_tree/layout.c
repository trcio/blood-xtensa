/* What esp_clk_tree.blood spells out, checked by the compiler that builds IDF. */
#include "esp_clk_tree.h"
#include "esp_err.h"
#include "hal/clk_tree_ll.h"
#include "soc/clk_tree_defs.h"
#include "soc/dport_reg.h"

_Static_assert(SOC_MOD_CLK_CPU == 1 && SOC_MOD_CLK_RTC_FAST == 2 && SOC_MOD_CLK_RTC_SLOW == 3 && SOC_MOD_CLK_APB == 4, "sources");
_Static_assert(SOC_MOD_CLK_PLL_D2 == 5 && SOC_MOD_CLK_PLL_F160M == 6 && SOC_MOD_CLK_XTAL32K == 7 && SOC_MOD_CLK_RC_FAST == 8, "sources");
_Static_assert(SOC_MOD_CLK_RC_FAST_D256 == 9 && SOC_MOD_CLK_XTAL == 10 && SOC_MOD_CLK_REF_TICK == 11 && SOC_MOD_CLK_APLL == 12, "sources");
_Static_assert(SOC_MOD_CLK_INVALID == 13 && ESP_CLK_TREE_SRC_FREQ_PRECISION_INVALID == 3 && ESP_FAIL == -1, "limits");
_Static_assert(DPORT_CPU_PER_CONF_REG == 0x3ff0003c && DPORT_CPUPERIOD_SEL_S == 0 && DPORT_CPUPERIOD_SEL_V == 3, "the PLL");
_Static_assert(CLK_LL_PLL_320M_FREQ_MHZ == 320 && CLK_LL_PLL_480M_FREQ_MHZ == 480 && CLK_LL_PLL_160M_FREQ_MHZ == 160 && MHZ == 1000000, "frequencies");
