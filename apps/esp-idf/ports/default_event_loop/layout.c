/* The C types and constants default_event_loop.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "esp_event.h"
#include "esp_task.h"

#ifdef CONFIG_NEWLIB_NANO_FORMAT
#define EXTRA 0
#else
#define EXTRA 512
#endif
#if CONFIG_LWIP_TCPIP_CORE_LOCKING
#define LOCKING 2048
#else
#define LOCKING 0
#endif

_Static_assert(sizeof(esp_event_loop_args_t) == 20 && offsetof(esp_event_loop_args_t, queue_size) == 0 && offsetof(esp_event_loop_args_t, task_name) == 4, "esp_event_loop_args_t");
_Static_assert(offsetof(esp_event_loop_args_t, task_priority) == 8 && offsetof(esp_event_loop_args_t, task_stack_size) == 12 && offsetof(esp_event_loop_args_t, task_core_id) == 16, "esp_event_loop_args_t");
_Static_assert(ESP_TASKD_EVENT_STACK == CONFIG_ESP_SYSTEM_EVENT_TASK_STACK_SIZE + EXTRA + LOCKING && ESP_TASKD_EVENT_PRIO == 20, "sys_evt's task");
_Static_assert(ESP_ERR_INVALID_STATE == 0x103 && sizeof(TickType_t) == 4, "esp_err_t and ticks");
