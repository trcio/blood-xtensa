/* The C types, registers and constants dac_oneshot.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "driver/dac_oneshot.h"
#include "esp_heap_caps.h"
#include "soc/rtc_io_reg.h"
#include "soc/sens_reg.h"

_Static_assert(sizeof(dac_oneshot_config_t) == 4 && offsetof(dac_oneshot_config_t, chan_id) == 0 && SOC_DAC_CHAN_NUM == 2, "dac_oneshot_config_t");
_Static_assert(RTC_IO_PAD_DAC1_REG == 0x3ff48484 && RTC_IO_PAD_DAC2_REG == 0x3ff48488 && RTC_IO_PDAC1_DAC_S == 19 && RTC_IO_PDAC1_DAC_V == 255 && RTC_IO_PDAC2_DAC_S == 19 && RTC_IO_PDAC2_DAC_V == 255, "output");
_Static_assert(SENS_SAR_DAC_CTRL2_REG == 0x3ff4889c && SENS_DAC_CW_EN1 == BIT(24) && SENS_DAC_CW_EN2 == BIT(25), "cosine generator");
_Static_assert((MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) == 0x804, "heap");
