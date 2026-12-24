/* The C types and constants esp_timer.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "sdkconfig.h"
#include "esp_heap_caps.h"
#include "esp_private/esp_timer_private.h"
#include "esp_private/startup_internal.h"
#include "esp_task.h"
#include "esp_timer.h"
#include "esp_timer_impl.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

_Static_assert(offsetof(esp_timer_create_args_t, callback) == 0 && offsetof(esp_timer_create_args_t, arg) == 4 && offsetof(esp_timer_create_args_t, dispatch_method) == 8, "esp_timer_create_args_t");
_Static_assert(offsetof(esp_timer_create_args_t, name) == 12 && offsetof(esp_timer_create_args_t, skip_unhandled_events) == 16, "esp_timer_create_args_t");
_Static_assert(sizeof(esp_timer_dispatch_t) == 4 && sizeof(((esp_timer_create_args_t *)0)->skip_unhandled_events) == 1, "esp_timer_create_args_t");
_Static_assert(ESP_TIMER_TASK == 0, "ESP_TIMER_TASK");
#ifdef CONFIG_ESP_TIMER_SUPPORTS_ISR_DISPATCH_METHOD
_Static_assert(ESP_TIMER_ISR == 1 && ESP_TIMER_MAX == 2, "ESP_TIMER_ISR");
#else
_Static_assert(ESP_TIMER_MAX == 1, "ESP_TIMER_MAX");
#endif
_Static_assert(sizeof(portMUX_TYPE) == 8 && portMUX_FREE_VAL == 0xB33FFFFF, "portMUX_TYPE");
_Static_assert(MALLOC_CAP_8BIT == 4 && MALLOC_CAP_INTERNAL == 2048, "heap");
_Static_assert(ESP_TASK_TIMER_PRIO == 22 && pdPASS == 1 && portMAX_DELAY == 0xFFFFFFFF && tskDEFAULT_INDEX_TO_NOTIFY == 0, "tasks");

const uint32_t blood_timer_task_stack = ESP_TASK_TIMER_STACK;

_Static_assert(sizeof(esp_system_init_fn_t) == 8 && offsetof(esp_system_init_fn_t, fn) == 0, "a start-up record is two words");
_Static_assert(offsetof(esp_system_init_fn_t, cores) == 4 && offsetof(esp_system_init_fn_t, stage) == 6, "cores | stage << 16");
_Static_assert(ESP_SYSTEM_INIT_STAGE_SECONDARY == 1 && ESP_OK == 0 && SOC_CPU_CORES_NUM == 2, "stage, result and cores");
