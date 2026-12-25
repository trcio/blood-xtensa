/* The C types and constants adc_cali.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "adc_cali_interface.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"

_Static_assert(sizeof(adc_cali_scheme_t) == 8 && offsetof(adc_cali_scheme_t, raw_to_voltage) == 0 && offsetof(adc_cali_scheme_t, ctx) == 4, "adc_cali_scheme_t");
_Static_assert(ADC_CALI_SCHEME_VER_LINE_FITTING == 1 && sizeof(adc_cali_scheme_ver_t) == 4, "schemes");
#if !ADC_CALI_SCHEME_LINE_FITTING_SUPPORTED
#error "adc_cali.blood knows line fitting, the ESP32's scheme"
#endif
