/* The C types esp_timer_impl_common.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "freertos/FreeRTOS.h"
#include "esp_timer_impl.h"

_Static_assert(sizeof(portMUX_TYPE) == 8 && offsetof(portMUX_TYPE, owner) == 0 && offsetof(portMUX_TYPE, count) == 4, "portMUX_TYPE");
_Static_assert(portMUX_FREE_VAL == 0xB33FFFFF, "a free lock");
#ifdef CONFIG_ESP_TIMER_SUPPORTS_ISR_DISPATCH_METHOD
_Static_assert(__builtin_types_compatible_p(__typeof__(esp_timer_impl_try_to_set_next_alarm), void (void)), "esp_timer_impl_try_to_set_next_alarm");
#endif
