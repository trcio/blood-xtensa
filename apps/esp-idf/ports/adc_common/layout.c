/* The C types and constants adc_common.blood spells out, checked by the compiler that builds IDF. */
#include "driver/gpio.h"
#include "hal/adc_types.h"
#include "soc/adc_periph.h"
#include "soc/soc_caps.h"

_Static_assert(sizeof(adc_channel_io_map) == 80 && sizeof(adc_channel_io_map[0]) == 40, "adc_channel_io_map");
_Static_assert(sizeof(adc_unit_t) == 4 && sizeof(adc_channel_t) == 4, "enums");
_Static_assert(SOC_ADC_PERIPH_NUM == 2 && SOC_ADC_CHANNEL_NUM(0) == 8 && SOC_ADC_CHANNEL_NUM(1) == 10 && SOC_ADC_MAX_CHANNEL_NUM == 10, "channels");
_Static_assert(SOC_GPIO_VALID_GPIO_MASK == 0xff0effffffULL, "pads");
#if SOC_ADC_CALIBRATION_V1_SUPPORTED
#error "adc_common.blood leaves out the hardware calibration, which the ESP32 lacks"
#endif
