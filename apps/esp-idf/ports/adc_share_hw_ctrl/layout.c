/* What adc_share_hw_ctrl.blood spells out, checked by the compiler that builds IDF. */
#include <sys/lock.h>
#include "esp_err.h"
#include "hal/adc_types.h"
#include "soc/soc_caps.h"

_Static_assert(ADC_UNIT_1 == 0 && ADC_UNIT_2 == 1 && sizeof(_lock_t) == 4 && ESP_ERR_TIMEOUT == 0x107, "units and their locks");
#if SOC_ADC_CALIBRATION_V1_SUPPORTED || SOC_RCC_IS_INDEPENDENT
#error "adc_share_hw_ctrl.blood leaves out what the ESP32 lacks"
#endif
