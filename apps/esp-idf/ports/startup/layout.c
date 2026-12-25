/* What startup.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "esp_private/startup_internal.h"
#include "soc/soc_caps.h"

_Static_assert(SOC_CPU_CORES_NUM == 2 && sizeof(esp_system_init_fn_t) == 8 && offsetof(esp_system_init_fn_t, fn) == 0, "a record");
_Static_assert(offsetof(esp_system_init_fn_t, cores) == 4 && offsetof(esp_system_init_fn_t, stage) == 6, "a record");
_Static_assert(ESP_SYSTEM_INIT_STAGE_CORE == 0 && ESP_SYSTEM_INIT_STAGE_SECONDARY == 1, "the stages");
