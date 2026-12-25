/* The C types, registers and constants dac_cosine.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "driver/dac_cosine.h"
#include "esp_heap_caps.h"
#include "hal/dac_ll.h"
#include "soc/clk_tree_defs.h"
#include "soc/rtc_cntl_reg.h"
#include "soc/sens_reg.h"

#define AT(field, offset) _Static_assert(offsetof(dac_cosine_config_t, field) == (offset), #field)
AT(chan_id, 0); AT(freq_hz, 4); AT(clk_src, 8); AT(atten, 12); AT(phase, 16); AT(offset, 20); AT(flags, 21);
_Static_assert(sizeof(dac_cosine_config_t) == 24 && SOC_DAC_CHAN_NUM == 2 && (MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) == 0x804, "dac_cosine_config_t");
_Static_assert(SENS_SAR_DAC_CTRL1_REG == 0x3ff48898 && SENS_SW_FSTEP_S == 0 && SENS_SW_FSTEP_V == 0xffff && SENS_SW_TONE_EN == BIT(16), "generator");
_Static_assert(SENS_SAR_DAC_CTRL2_REG == 0x3ff4889c && SENS_DAC_DC1_S == 0 && SENS_DAC_DC2_S == 8 && SENS_DAC_DC1_V == 255, "offset");
_Static_assert(SENS_DAC_SCALE1_S == 16 && SENS_DAC_SCALE2_S == 18 && SENS_DAC_SCALE1_V == 3 && SENS_DAC_INV1_S == 20 && SENS_DAC_INV2_S == 22 && SENS_DAC_INV1_V == 3, "amplitude and phase");
_Static_assert(SENS_DAC_CW_EN1 == BIT(24) && SENS_DAC_CW_EN2 == BIT(25) && DAC_LL_CW_PHASE_180 == 3, "switches");
_Static_assert(RTC_CNTL_CLK_CONF_REG == 0x3ff48070 && RTC_CNTL_CK8M_DIV_SEL_S == 12 && RTC_CNTL_CK8M_DIV_SEL_V == 7 && SOC_CLK_RC_FAST_FREQ_APPROX == 8500000, "oscillator");
