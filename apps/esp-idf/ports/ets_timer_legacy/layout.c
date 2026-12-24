/* The C types ets_timer_legacy.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "esp_timer.h"
#include "esp32/rom/ets_sys.h"

_Static_assert(sizeof(ETSTimer) == 20 && offsetof(ETSTimer, timer_next) == 0 && offsetof(ETSTimer, timer_expire) == 4 && offsetof(ETSTimer, timer_period) == 8, "ETSTimer");
_Static_assert(offsetof(ETSTimer, timer_func) == 12 && offsetof(ETSTimer, timer_arg) == 16, "ETSTimer");
_Static_assert(sizeof(esp_timer_create_args_t) == 20 && offsetof(esp_timer_create_args_t, callback) == 0 && offsetof(esp_timer_create_args_t, arg) == 4, "esp_timer_create_args_t");
_Static_assert(offsetof(esp_timer_create_args_t, dispatch_method) == 8 && offsetof(esp_timer_create_args_t, name) == 12, "esp_timer_create_args_t");
_Static_assert(offsetof(esp_timer_create_args_t, skip_unhandled_events) == 16 && sizeof(esp_timer_dispatch_t) == 4 && ESP_TIMER_TASK == 0, "esp_timer_create_args_t");
