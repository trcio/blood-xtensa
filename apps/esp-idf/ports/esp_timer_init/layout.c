/* The record esp_timer_init.blood writes as two words, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "esp_err.h"
#include "esp_private/startup_internal.h"

_Static_assert(sizeof(esp_system_init_fn_t) == 8 && offsetof(esp_system_init_fn_t, fn) == 0, "a record is two words");
_Static_assert(offsetof(esp_system_init_fn_t, cores) == 4 && offsetof(esp_system_init_fn_t, stage) == 6, "cores | stage << 16");
_Static_assert(ESP_SYSTEM_INIT_STAGE_CORE == 0 && ESP_OK == 0, "stage and result");
