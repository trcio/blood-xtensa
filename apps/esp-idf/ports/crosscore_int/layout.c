/* The registers and constants crosscore_int.blood spells out, checked by the compiler that builds IDF. */
#include "freertos/FreeRTOS.h"
#include "esp_err.h"
#include "esp_intr_alloc.h"
#include "soc/dport_reg.h"
#include "soc/interrupts.h"

_Static_assert(DPORT_CPU_INTR_FROM_CPU_0_REG == 0x3FF000DC && DPORT_CPU_INTR_FROM_CPU_1_REG == 0x3FF000E0, "registers");
_Static_assert(DPORT_CPU_INTR_FROM_CPU_0 == 1 && DPORT_CPU_INTR_FROM_CPU_1 == 1, "their bit");
_Static_assert(ETS_FROM_CPU_INTR0_SOURCE == 24 && ETS_FROM_CPU_INTR1_SOURCE == 25 && ESP_INTR_FLAG_IRAM == 1024, "interrupts");
_Static_assert(sizeof(portMUX_TYPE) == 8 && portMUX_FREE_VAL == 0xB33FFFFF && CONFIG_FREERTOS_NUMBER_OF_CORES <= 2, "FreeRTOS");
