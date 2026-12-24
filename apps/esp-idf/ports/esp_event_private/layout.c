/* The C types esp_event_private.blood addresses by offset, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "esp_event.h"
#include "esp_event_internal.h"

#ifdef CONFIG_ESP_EVENT_LOOP_PROFILING
#define HANDLER_NEXT 16
#else
#define HANDLER_NEXT 4
#endif

_Static_assert(offsetof(esp_event_loop_instance_t, mutex) == 16 && offsetof(esp_event_loop_instance_t, loop_nodes) == 20, "esp_event_loop_instance_t");
_Static_assert(offsetof(esp_event_loop_node_t, handlers) == 0 && offsetof(esp_event_loop_node_t, base_nodes) == 4 && offsetof(esp_event_loop_node_t, next) == 8, "esp_event_loop_node_t");
_Static_assert(offsetof(esp_event_base_node_t, base) == 0 && offsetof(esp_event_base_node_t, handlers) == 4, "esp_event_base_node_t");
_Static_assert(offsetof(esp_event_base_node_t, id_nodes) == 8 && offsetof(esp_event_base_node_t, next) == 12, "esp_event_base_node_t");
_Static_assert(offsetof(esp_event_id_node_t, id) == 0 && offsetof(esp_event_id_node_t, handlers) == 4 && offsetof(esp_event_id_node_t, next) == 8, "esp_event_id_node_t");
_Static_assert(offsetof(esp_event_handler_node_t, handler_ctx) == 0 && offsetof(esp_event_handler_node_t, next) == HANDLER_NEXT, "esp_event_handler_node_t");
_Static_assert(offsetof(esp_event_handler_instance_context_t, handler) == 0, "esp_event_handler_instance_context_t");
_Static_assert(ESP_EVENT_ANY_BASE == NULL && ESP_EVENT_ANY_ID == -1, "wildcards");
