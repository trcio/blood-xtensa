/* The C types, registers and constants adc_cali_line_fitting.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "adc_cali_interface.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_heap_caps.h"
#include "soc/efuse_reg.h"
#include "soc/soc_caps.h"

_Static_assert(sizeof(adc_cali_scheme_t) == 8 && offsetof(adc_cali_scheme_t, raw_to_voltage) == 0 && offsetof(adc_cali_scheme_t, ctx) == 4, "adc_cali_scheme_t");
_Static_assert(sizeof(adc_cali_line_fitting_config_t) == 16 && offsetof(adc_cali_line_fitting_config_t, unit_id) == 0, "adc_cali_line_fitting_config_t");
_Static_assert(offsetof(adc_cali_line_fitting_config_t, atten) == 4 && offsetof(adc_cali_line_fitting_config_t, bitwidth) == 8 && offsetof(adc_cali_line_fitting_config_t, default_vref) == 12, "adc_cali_line_fitting_config_t");
_Static_assert(ADC_CALI_LINE_FITTING_EFUSE_VAL_EFUSE_VREF == 0 && ADC_CALI_LINE_FITTING_EFUSE_VAL_EFUSE_TP == 1 && ADC_CALI_LINE_FITTING_EFUSE_VAL_DEFAULT_VREF == 2, "sources");
_Static_assert(EFUSE_BLK0_RDATA3_REG == 0x3ff5a00c && EFUSE_BLK0_RDATA4_REG == 0x3ff5a010 && EFUSE_BLK3_RDATA3_REG == 0x3ff5a084, "eFuse words");
_Static_assert(EFUSE_RD_BLK3_PART_RESERVE == BIT(14) && EFUSE_RD_ADC_VREF_S == 8 && EFUSE_RD_ADC_VREF_V == 31, "block 0");
_Static_assert(EFUSE_RD_ADC1_TP_LOW_S == 0 && EFUSE_RD_ADC1_TP_HIGH_S == 7 && EFUSE_RD_ADC2_TP_LOW_S == 16 && EFUSE_RD_ADC2_TP_HIGH_S == 23, "block 3");
_Static_assert(EFUSE_RD_ADC1_TP_LOW_V == 127 && EFUSE_RD_ADC1_TP_HIGH_V == 511 && EFUSE_RD_ADC2_TP_LOW_V == 127 && EFUSE_RD_ADC2_TP_HIGH_V == 511, "block 3");
_Static_assert(SOC_ADC_PERIPH_NUM == 2 && SOC_ADC_ATTEN_NUM == 4 && ADC_ATTEN_DB_12 == 3 && ADC_BITWIDTH_DEFAULT == 0, "ADC");
_Static_assert(SOC_ADC_RTC_MIN_BITWIDTH == 9 && SOC_ADC_RTC_MAX_BITWIDTH == 12 && (MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) == 0x804, "widths and heap");
