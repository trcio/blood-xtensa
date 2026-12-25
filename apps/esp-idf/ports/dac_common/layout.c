/* The C types, registers and constants dac_common.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "hal/rtc_io_types.h"
#include "soc/dac_periph.h"
#include "soc/rtc_io_reg.h"
#include "soc/sens_reg.h"
#include "soc/soc_caps.h"

_Static_assert(offsetof(dac_signal_conn_t, dac_channel_io_num) == 0 && sizeof(dac_periph_signal.dac_channel_io_num[0]) == 1 && SOC_DAC_CHAN_NUM == 2, "dac_periph_signal");
_Static_assert(RTC_IO_PAD_DAC1_REG == 0x3ff48484 && RTC_IO_PAD_DAC2_REG == 0x3ff48488 && RTC_GPIO_MODE_DISABLED == 3, "pads");
_Static_assert(RTC_IO_PDAC1_DAC_XPD_FORCE == BIT(10) && RTC_IO_PDAC1_XPD_DAC == BIT(18) && RTC_IO_PDAC2_DAC_XPD_FORCE == BIT(10) && RTC_IO_PDAC2_XPD_DAC == BIT(18), "power");
_Static_assert(SENS_SAR_MEAS_CTRL2_REG == 0x3ff488a0 && SENS_SAR1_DAC_XPD_FSM_S == 0 && SENS_SAR1_DAC_XPD_FSM_V == 15, "ADC");
