/* What regi2c_ctrl.blood leaves out, checked by the compiler that builds IDF. */
#include "hal/regi2c_ctrl.h"
#include "soc/soc_caps.h"

#if REGI2C_ANA_CALI_PD_WORKAROUND || SOC_TEMPERATURE_SENSOR_SUPPORT_SLEEP_RETENTION
#error "regi2c_ctrl.blood leaves out what the ESP32 lacks"
#endif
