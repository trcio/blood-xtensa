/* What panic_handler.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "esp_private/panic_internal.h"
#include "esp_private/panic_reason.h"
#include "soc/soc_caps.h"
#include "xtensa/config/extreg.h"

_Static_assert(SOC_CPU_CORES_NUM == 2 && PANIC_RSN_INTWDT_CPU0 == 5 && PANIC_RSN_INTWDT_CPU1 == 6 && PANIC_RSN_CACHEERR == 7, "causes");
_Static_assert(sizeof(panic_info_t) == 36 && offsetof(panic_info_t, core) == 0 && offsetof(panic_info_t, exception) == 4 && offsetof(panic_info_t, reason) == 8, "panic_info_t");
_Static_assert(offsetof(panic_info_t, description) == 12 && offsetof(panic_info_t, details) == 16 && offsetof(panic_info_t, state) == 20, "panic_info_t");
_Static_assert(offsetof(panic_info_t, addr) == 24 && offsetof(panic_info_t, frame) == 28 && offsetof(panic_info_t, pseudo_excause) == 32, "panic_info_t");
_Static_assert(PANIC_EXCEPTION_FAULT == 4 && sizeof(g_panic_abort) == 1 && DSRSET == 0x10200c, "the rest");
#if CONFIG_ESP_SYSTEM_HW_STACK_GUARD
#error "panic_handler.blood leaves out what the ESP32 lacks"
#endif
