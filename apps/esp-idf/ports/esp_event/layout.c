/* The C types and constants esp_event.blood spells out, checked by the compiler that builds IDF. */
#include <inttypes.h>
#include <stddef.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "esp_event.h"
#include "esp_event_internal.h"
#include "esp_log.h"

#define AT(type, field, offset) _Static_assert(offsetof(type, field) == (offset), #type " " #field)
AT(esp_event_loop_instance_t, name, 0); AT(esp_event_loop_instance_t, queue, 4); AT(esp_event_loop_instance_t, task, 8);
AT(esp_event_loop_instance_t, running_task, 12); AT(esp_event_loop_instance_t, mutex, 16); AT(esp_event_loop_instance_t, loop_nodes, 20);
AT(esp_event_loop_node_t, handlers, 0); AT(esp_event_loop_node_t, base_nodes, 4); AT(esp_event_loop_node_t, next, 8);
AT(esp_event_base_node_t, base, 0); AT(esp_event_base_node_t, handlers, 4); AT(esp_event_base_node_t, id_nodes, 8); AT(esp_event_base_node_t, next, 12);
AT(esp_event_id_node_t, id, 0); AT(esp_event_id_node_t, handlers, 4); AT(esp_event_id_node_t, next, 8);
AT(esp_event_handler_node_t, handler_ctx, 0);
#ifdef CONFIG_ESP_EVENT_LOOP_PROFILING
AT(esp_event_loop_instance_t, events_received, 24); AT(esp_event_loop_instance_t, events_dropped, 28); AT(esp_event_loop_instance_t, next, 32);
AT(esp_event_handler_node_t, invoked, 4); AT(esp_event_handler_node_t, time, 8); AT(esp_event_handler_node_t, next, 16); AT(esp_event_handler_node_t, unregistered, 20);
_Static_assert(sizeof(esp_event_loop_instance_t) == 36 && sizeof(esp_event_handler_node_t) == 24, "sizes with profiling");
#else
AT(esp_event_handler_node_t, next, 4); AT(esp_event_handler_node_t, unregistered, 8);
_Static_assert(sizeof(esp_event_loop_instance_t) == 24 && sizeof(esp_event_handler_node_t) == 12, "sizes without profiling");
#endif
AT(esp_event_handler_instance_context_t, handler, 0); AT(esp_event_handler_instance_context_t, arg, 4);
AT(esp_event_loop_args_t, queue_size, 0); AT(esp_event_loop_args_t, task_name, 4); AT(esp_event_loop_args_t, task_priority, 8);
AT(esp_event_loop_args_t, task_stack_size, 12); AT(esp_event_loop_args_t, task_core_id, 16);
AT(esp_event_remove_handler_context_t, loop, 0); AT(esp_event_remove_handler_context_t, event_base, 4); AT(esp_event_remove_handler_context_t, event_id, 8);
AT(esp_event_remove_handler_context_t, handler_ctx, 12); AT(esp_event_remove_handler_context_t, legacy, 16);
#if CONFIG_ESP_EVENT_POST_FROM_ISR
AT(esp_event_post_instance_t, data_allocated, 0); AT(esp_event_post_instance_t, data_set, 1);
#define POST 4
#else
#define POST 0
#endif
AT(esp_event_post_instance_t, base, POST); AT(esp_event_post_instance_t, id, POST + 4); AT(esp_event_post_instance_t, data, POST + 8);
_Static_assert(sizeof(esp_event_post_instance_t) == POST + 12, "esp_event_post_instance_t");
_Static_assert(sizeof(esp_event_loop_node_t) == 12 && sizeof(esp_event_base_node_t) == 16 && sizeof(esp_event_id_node_t) == 12, "sizes of the nodes");
_Static_assert(sizeof(esp_event_handler_instance_context_t) == 8 && sizeof(esp_event_remove_handler_context_t) == 20, "sizes of the requests");
_Static_assert(ESP_EVENT_ANY_BASE == NULL && ESP_EVENT_ANY_ID == -1, "wildcards");
_Static_assert(sizeof("LOOP @%p,%s rx:%" PRIu32 " dr:%" PRIu32 "\n") == 27, "LOOP_DUMP_FORMAT");
_Static_assert(sizeof("  HANDLER @%p ev:%s,%s inv:%" PRIu32 " time:%lld us\n") == 45, "HANDLER_DUMP_FORMAT");
_Static_assert(queueQUEUE_TYPE_BASE == 0 && queueSEND_TO_BACK == 0 && queueQUEUE_TYPE_RECURSIVE_MUTEX == 4 && pdPASS == 1 && portMAX_DELAY == 0xffffffff, "FreeRTOS");
_Static_assert(sizeof(portMUX_TYPE) == 8 && portMUX_FREE_VAL == 0xB33FFFFF && sizeof(TickType_t) == 4, "portMUX_TYPE");
_Static_assert(ESP_FAIL == -1 && ESP_ERR_NO_MEM == 0x101 && ESP_ERR_INVALID_ARG == 0x102 && ESP_ERR_NOT_FOUND == 0x105 && ESP_ERR_TIMEOUT == 0x107, "esp_err_t");
_Static_assert(ESP_LOG_ERROR == 1 && ESP_LOG_WARN == 2 && ESP_LOG_DEBUG == 4, "log levels");
