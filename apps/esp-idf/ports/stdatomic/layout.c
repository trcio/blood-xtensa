/* The C types and constants stdatomic.blood spells out, checked by the compiler that builds IDF. */
#include "priv_include/esp_stdatomic.h"
#include "freertos/FreeRTOS.h"

_Static_assert(HAS_ATOMICS_32 && !HAS_ATOMICS_64 && SOC_CPU_CORES_NUM > 1, "stdatomic.blood has the 8-byte functions only, and a spinlock");
_Static_assert(sizeof(unsigned long long) == 8 && __ATOMIC_SEQ_CST == 5, "atomics");
_Static_assert(sizeof(portMUX_TYPE) == 8 && portMUX_FREE_VAL == 0xB33FFFFF, "portMUX_TYPE");
