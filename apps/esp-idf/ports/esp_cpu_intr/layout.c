/* What esp_cpu_intr.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "esp_cpu.h"
#include "sdkconfig.h"
#include "soc/soc_caps.h"

_Static_assert(SOC_CPU_CORES_NUM == 2 && SOC_CPU_INTR_NUM == 32, "cores and interrupts");
_Static_assert(ESP_CPU_INTR_TYPE_LEVEL == 0 && ESP_CPU_INTR_TYPE_EDGE == 1 && ESP_CPU_INTR_TYPE_NA == 2, "types");
_Static_assert(ESP_CPU_INTR_DESC_FLAG_SPECIAL == 1 && ESP_CPU_INTR_DESC_FLAG_RESVD == 2, "flags");
_Static_assert(offsetof(esp_cpu_intr_desc_t, priority) == 0 && offsetof(esp_cpu_intr_desc_t, type) == 4 && offsetof(esp_cpu_intr_desc_t, flags) == 8, "esp_cpu_intr_desc_t");
/* C asks whether the core's option is there at all; the Blood asks for the controller's. */
#if defined(CONFIG_BTDM_CTRL_PINNED_TO_CORE) != defined(CONFIG_BT_CONTROLLER_ENABLED)
#error "Bluetooth's core without its controller"
#endif
#if !CONFIG_ESP_SYSTEM_CHECK_INT_LEVEL_5 && !CONFIG_ESP_SYSTEM_CHECK_INT_LEVEL_4
#error "neither level is chosen"
#endif
