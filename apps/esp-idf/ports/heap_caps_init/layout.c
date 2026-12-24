/* The C types and constants heap_caps_init.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_private/startup_internal.h"
#include "heap_memory_layout.h"
#include "heap_private.h"

#if CONFIG_HEAP_TLSF_USE_ROM_IMPL
#error "the ESP32 has no heap in its ROM, and heap_caps_init.blood no code for one"
#endif
_Static_assert(sizeof(((heap_t *)0)->caps) == 12 && offsetof(heap_t, start) == 12 && offsetof(heap_t, end) == 16, "heap_t");
_Static_assert(offsetof(heap_t, heap_mux) == 20 && offsetof(heap_t, heap) == 28 && offsetof(heap_t, next) == 32, "its lock and list");
_Static_assert(sizeof(heap_t) == 36 && sizeof(registered_heaps) == 4 && HEAP_SIZE_MAX == 0x400000, "its size");
_Static_assert(offsetof(soc_memory_region_t, start) == 0 && offsetof(soc_memory_region_t, size) == 4 && offsetof(soc_memory_region_t, type) == 8, "a region");
_Static_assert(offsetof(soc_memory_region_t, iram_address) == 12 && offsetof(soc_memory_region_t, startup_stack) == 16, "the rest of it");
_Static_assert(sizeof(soc_memory_region_t) == 20 && sizeof(soc_memory_type_desc_t) == 16 && offsetof(soc_memory_type_desc_t, caps) == 4, "a type of memory");
_Static_assert(MALLOC_CAP_8BIT == 4 && MALLOC_CAP_INTERNAL == 0x800, "capabilities");
_Static_assert(sizeof(portMUX_TYPE) == 8 && portMUX_FREE_VAL == 0xB33FFFFF, "a lock");
_Static_assert(ESP_LOG_INFO == 3 && ESP_LOG_DEBUG == 4 && sizeof(esp_log_level_t) == 4, "log levels");
_Static_assert(ESP_ERR_INVALID_SIZE == 0x104 && ESP_FAIL == -1, "errors");
_Static_assert(offsetof(esp_system_init_fn_t, cores) == 4 && offsetof(esp_system_init_fn_t, stage) == 6 && ESP_SYSTEM_INIT_STAGE_CORE == 0, "a start-up record");
